#include "listfeaturedjob.h"

#include "../appsparser.h"
#include "../../../core/command.h"

#include <KLocalizedString>

#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QXmlStreamReader>
#include <QtConcurrentRun>

using namespace Qt::StringLiterals;

namespace Flatpak
{

namespace
{

// The apps of ids in the AppStream catalog of folder (activeAppstreamFolder()),
// in the order of ids: their untranslated name and summary, their newest
// release and their biggest cached icon, if its image is there. Some ids end
// in .desktop there.
QList<FeaturedPackage> readFeaturedApps(const QString &folder, const QStringList &ids)
{
    QFile catalog(folder + u"/appstream.xml"_s);
    if (!catalog.open(QIODevice::ReadOnly)) {
        return {};
    }
    QXmlStreamReader reader(&catalog);
    if (!reader.readNextStartElement() || reader.name() != u"components"_s) {
        return {};
    }
    QHash<QString, FeaturedPackage> found;
    while (reader.readNextStartElement()) {
        if (reader.name() != u"component"_s) {
            reader.skipCurrentElement();
            continue;
        }
        SearchResult app{.source = u"flatpak"_s, .id = {}, .name = {}, .version = {}, .description = {}, .shortId = {}};
        QString iconPath;
        int iconSize = 0;
        while (reader.readNextStartElement()) {
            const bool isTranslation = reader.attributes().hasAttribute(u"xml:lang"_s);
            if (reader.name() == u"id"_s) {
                app.id = reader.readElementText();
            } else if (reader.name() == u"name"_s && !isTranslation) {
                app.name = reader.readElementText();
            } else if (reader.name() == u"summary"_s && !isTranslation) {
                app.description = reader.readElementText();
            } else if (reader.name() == u"icon"_s && reader.attributes().value(u"type"_s) == u"cached"_s) {
                const int size = reader.attributes().value(u"width"_s).toInt();
                const QString path = u"%1/icons/%2x%2/%3"_s.arg(folder).arg(size).arg(reader.readElementText());
                if (size > iconSize && QFileInfo::exists(path)) {
                    iconSize = size;
                    iconPath = path;
                }
            } else if (reader.name() == u"releases"_s) {
                // The newest first.
                while (reader.readNextStartElement()) {
                    if (app.version.isEmpty() && reader.name() == u"release"_s) {
                        app.version = reader.attributes().value(u"version"_s).toString();
                    }
                    reader.skipCurrentElement();
                }
            } else {
                reader.skipCurrentElement();
            }
        }
        if (app.id.endsWith(u".desktop"_s)) {
            app.id.chop(8);
        }
        if (ids.contains(app.id)) {
            app.shortId = app.id.section(u'.', -1);
            found.insert(app.id, {.package = app, .iconPath = iconPath, .isInstalled = false});
        }
    }
    QList<FeaturedPackage> apps;
    for (const QString &id : ids) {
        if (found.contains(id)) {
            apps.append(found.value(id));
        }
    }
    return apps;
}

}

ListFeaturedJob::ListFeaturedJob(const QStringList &ids, const Paths &paths, QObject *parent)
    : ::ListFeaturedJob(ids, parent)
    , m_paths(paths)
{
}

void ListFeaturedJob::start()
{
    connect(&m_catalogWatcher, &QFutureWatcher<QList<FeaturedPackage>>::finished, this, [this] {
        m_packages = m_catalogWatcher.result();
        // Without a catalog yet (zum update downloads it), nothing to look for.
        if (m_packages.isEmpty()) {
            succeed();
            return;
        }
        findInstalled();
    });
    m_catalogWatcher.setFuture(QtConcurrent::run(readFeaturedApps, m_paths.activeAppstreamFolder(), m_ids));
}

QList<FeaturedPackage> ListFeaturedJob::packages() const
{
    return m_packages;
}

void ListFeaturedJob::findInstalled()
{
    const QStringList arguments{u"list"_s, u"--system"_s, u"--app"_s, u"--columns=application,name,version,description"_s};
    run(Command::asUser(m_paths.flatpak, arguments, this), [this](bool succeeded, const QString &printed) {
        if (!succeeded) {
            fail(i18n("Flatpak couldn't list what it has installed."));
            return;
        }
        QStringList installedIds;
        for (const SearchResult &installed : parseApps(printed)) {
            installedIds.append(installed.id);
        }
        for (FeaturedPackage &app : m_packages) {
            app.isInstalled = installedIds.contains(app.package.id);
        }
        succeed();
    });
}

}
