#include "listinstalledjob.h"

#include "../appsparser.h"
#include "../../../core/command.h"

#include <KLocalizedString>

#include <QTimer>

using namespace Qt::StringLiterals;

namespace Flatpak
{

ListInstalledJob::ListInstalledJob(const Paths &paths, QObject *parent)
    : ::ListInstalledJob(parent)
    , m_paths(paths)
{
}

void ListInstalledJob::start()
{
    QTimer::singleShot(0, this, [this] {
        const QString runningText = i18n("Listing what Flatpak has installed...");
        Q_EMIT stepStarted(runningText);
        const QStringList arguments{u"list"_s, u"--system"_s, u"--app"_s, u"--columns=application,name,version,description"_s};
        run(Command::asUser(m_paths.flatpak, arguments, this), [this, runningText](bool succeeded, const QString &printed) {
            if (!succeeded) {
                Q_EMIT stepFinished(runningText, false);
                fail(i18n("Flatpak couldn't list what it has installed."));
                return;
            }
            m_packages = parseApps(printed);
            Q_EMIT stepFinished(i18n("Flatpak's installed apps listed"), true);
            succeed();
        });
    });
}

QList<SearchResult> ListInstalledJob::packages() const
{
    return m_packages;
}

}
