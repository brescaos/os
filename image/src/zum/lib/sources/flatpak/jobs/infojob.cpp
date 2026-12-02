#include "infojob.h"

#include "../../../core/command.h"

#include <KLocalizedString>

#include <QFile>
#include <QFutureWatcher>
#include <QMap>
#include <QTimer>
#include <QXmlStreamReader>
#include <QtConcurrentRun>

using namespace Qt::StringLiterals;

namespace Flatpak
{

namespace
{

// What flatpak remote-info and flatpak info print: a line "Key: value" each,
// after a title.
QMap<QString, QString> parseFields(const QString &printed)
{
    QMap<QString, QString> fields;
    for (const QString &line : printed.split(u'\n', Qt::SkipEmptyParts)) {
        const qsizetype separator = line.indexOf(u": "_s);
        if (separator > 0) {
            fields.insert(line.left(separator).trimmed(), line.mid(separator + 2).trimmed());
        }
    }
    return fields;
}

// What the AppStream catalog says of an app that flatpak doesn't.
struct CatalogEntry {
    QString homepage;
    QString fullDescription;
    QStringList screenshots;
};

// A <description> as plain text: its paragraphs (<p>) separated by an empty
// line, its lists' items (<ul>, <ol>) each "• item" on its line, the text of
// what's inside them (<em>, <code>) kept. Its translations (xml:lang) are
// skipped.
QString readDescription(QXmlStreamReader &reader)
{
    const auto isTranslation = [&reader] {
        return reader.attributes().hasAttribute(u"xml:lang"_s);
    };
    QStringList blocks;
    while (reader.readNextStartElement()) {
        if (isTranslation()) {
            reader.skipCurrentElement();
        } else if (reader.name() == u"p"_s) {
            blocks << reader.readElementText(QXmlStreamReader::IncludeChildElements).simplified();
        } else if (reader.name() == u"ul"_s || reader.name() == u"ol"_s) {
            QStringList items;
            while (reader.readNextStartElement()) {
                if (reader.name() == u"li"_s && !isTranslation()) {
                    items << u"• "_s + reader.readElementText(QXmlStreamReader::IncludeChildElements).simplified();
                } else {
                    reader.skipCurrentElement();
                }
            }
            blocks << items.join(u'\n');
        } else {
            reader.skipCurrentElement();
        }
    }
    blocks.removeAll(QString());
    return blocks.join(u"\n\n"_s);
}

// Of a <screenshot>, its smallest thumbnail at least 624 pixels wide, else
// its original; empty if it has no image (a video's).
QString readScreenshot(QXmlStreamReader &reader)
{
    QString original;
    QString thumbnail;
    int thumbnailWidth = 0;
    while (reader.readNextStartElement()) {
        if (reader.name() != u"image"_s) {
            reader.skipCurrentElement();
            continue;
        }
        // Without a type, it's the original.
        const bool isThumbnail = reader.attributes().value(u"type"_s) == u"thumbnail"_s;
        const int width = reader.attributes().value(u"width"_s).toInt();
        const QString url = reader.readElementText().trimmed();
        if (!isThumbnail) {
            original = url;
        } else if (width >= 624 && (thumbnail.isEmpty() || width < thumbnailWidth)) {
            thumbnail = url;
            thumbnailWidth = width;
        }
    }
    return thumbnail.isEmpty() ? original : thumbnail;
}

// The website (<url type="homepage">), description and screenshots of the
// component id in the AppStream catalog path; empty if it isn't there. Some
// ids end in .desktop there.
CatalogEntry readCatalogEntry(const QString &path, const QString &id)
{
    QFile catalog(path);
    if (!catalog.open(QIODevice::ReadOnly)) {
        return {};
    }
    QXmlStreamReader reader(&catalog);
    if (!reader.readNextStartElement() || reader.name() != u"components"_s) {
        return {};
    }
    while (reader.readNextStartElement()) {
        if (reader.name() != u"component"_s) {
            reader.skipCurrentElement();
            continue;
        }
        QString componentId;
        CatalogEntry entry;
        while (reader.readNextStartElement()) {
            if (reader.name() == u"id"_s) {
                componentId = reader.readElementText();
            } else if (reader.name() == u"url"_s && reader.attributes().value(u"type"_s) == u"homepage"_s) {
                entry.homepage = reader.readElementText();
            } else if (reader.name() == u"description"_s && !reader.attributes().hasAttribute(u"xml:lang"_s)) {
                entry.fullDescription = readDescription(reader);
            } else if (reader.name() == u"screenshots"_s) {
                while (reader.readNextStartElement()) {
                    if (reader.name() != u"screenshot"_s) {
                        reader.skipCurrentElement();
                        continue;
                    }
                    const QString screenshot = readScreenshot(reader);
                    if (!screenshot.isEmpty()) {
                        entry.screenshots << screenshot;
                    }
                }
            } else {
                reader.skipCurrentElement();
            }
        }
        if (componentId == id || componentId == id + u".desktop"_s) {
            return entry;
        }
    }
    return {};
}

}

InfoJob::InfoJob(const SearchResult &package, const Paths &paths, QObject *parent)
    : ::InfoJob(package, parent)
    , m_paths(paths)
{
}

void InfoJob::start()
{
    QTimer::singleShot(0, this, [this] {
        const QString runningText = i18n("Looking %1 up in Flatpak...", m_package.id);
        Q_EMIT stepStarted(runningText);
        const QStringList arguments{u"remote-info"_s, u"--system"_s, remote, m_package.id};
        run(Command::asUser(m_paths.flatpak, arguments, this), [this, runningText](bool succeeded, const QString &printed) {
            if (!succeeded) {
                Q_EMIT stepFinished(runningText, false);
                fail(i18n("Flatpak couldn't say what %1 is.", m_package.id));
                return;
            }
            const QMap<QString, QString> fields = parseFields(printed);
            m_info.package = m_package;
            m_info.package.version = fields.value(u"Version"_s, m_package.version);
            m_info.license = fields.value(u"License"_s);
            m_info.downloadSize = fields.value(u"Download"_s);
            // What it needs is its runtime: <id>/<arch>/<version>, shown
            // without the arch.
            const QStringList runtime = fields.value(u"Runtime"_s).split(u'/');
            if (runtime.size() == 3) {
                m_info.dependencies = {runtime.at(0) + u' ' + runtime.at(2)};
            }
            findInstalledVersion(fields.value(u"Commit"_s));
        });
    });
}

PackageInfo InfoJob::info() const
{
    return m_info;
}

void InfoJob::findInstalledVersion(const QString &remoteCommit)
{
    // It fails if it isn't installed.
    run(Command::asUser(m_paths.flatpak, {u"info"_s, u"--system"_s, m_package.id}, this),
        [this, remoteCommit](bool succeeded, const QString &printed) {
        m_info.isInstalled = succeeded;
        if (succeeded) {
            const QMap<QString, QString> fields = parseFields(printed);
            m_info.installedVersion = fields.value(u"Version"_s);
            const QString installedCommit = fields.value(u"Commit"_s);
            if (!installedCommit.isEmpty() && !remoteCommit.isEmpty()) {
                m_info.isUpdateAvailable = installedCommit != remoteCommit;
            }
        }
        readCatalog();
    });
}

void InfoJob::readCatalog()
{
    auto *watcher = new QFutureWatcher<CatalogEntry>(this);
    connect(watcher, &QFutureWatcher<CatalogEntry>::finished, this, [this, watcher] {
        const CatalogEntry entry = watcher->result();
        m_info.homepage = entry.homepage;
        m_info.fullDescription = entry.fullDescription;
        m_info.screenshots = entry.screenshots;
        Q_EMIT stepFinished(i18n("%1 looked up in Flatpak", m_package.id), true);
        succeed();
    });
    const QString catalog = m_paths.activeAppstreamFolder() + u"/appstream.xml"_s;
    watcher->setFuture(QtConcurrent::run(readCatalogEntry, catalog, m_package.id));
}

}
