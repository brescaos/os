#include "info.h"

#include "../../../core/command.h"

#include <KLocalizedString>

#include <QMap>
#include <QTimer>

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
            findInstalledVersion();
        });
    });
}

PackageInfo InfoJob::info() const
{
    return m_info;
}

void InfoJob::findInstalledVersion()
{
    // It fails if it isn't installed.
    run(Command::asUser(m_paths.flatpak, {u"info"_s, u"--system"_s, m_package.id}, this), [this](bool succeeded, const QString &printed) {
        m_info.isInstalled = succeeded;
        if (succeeded) {
            m_info.installedVersion = parseFields(printed).value(u"Version"_s);
        }
        Q_EMIT stepFinished(i18n("%1 looked up in Flatpak", m_package.id), true);
        succeed();
    });
}

}
