#include "uninstalljob.h"

#include "../unit.h"
#include "../../../core/command.h"

#include <KLocalizedString>

#include <QCoreApplication>
#include <QTimer>

using namespace Qt::StringLiterals;

namespace Flatpak
{

UninstallJob::UninstallJob(const SearchResult &app, const Paths &paths, QObject *parent)
    : ::Job(parent)
    , m_app(app)
    , m_paths(paths)
{
}

void UninstallJob::start()
{
    QTimer::singleShot(0, this, [this] {
        removeApp();
    });
}

void UninstallJob::removeApp()
{
    const QString runningText = i18n("Removing %1 (%2) with Flatpak...", m_app.name, m_app.id);
    Q_EMIT stepStarted(runningText);
    runInUnit({u"uninstall"_s, u"--system"_s, u"--noninteractive"_s, m_app.id}, [this, runningText](bool succeeded) {
        Q_EMIT stepFinished(succeeded ? i18n("%1 removed", m_app.name) : runningText, succeeded);
        if (succeeded) {
            removeUnusedRuntimes();
        } else {
            fail(i18n("%1 couldn't be removed.", m_app.name));
        }
    });
}

void UninstallJob::removeUnusedRuntimes()
{
    const QString runningText = i18n("Removing the runtimes nothing uses (flatpak uninstall --unused)...");
    Q_EMIT stepStarted(runningText);
    runInUnit({u"uninstall"_s, u"--system"_s, u"--noninteractive"_s, u"--unused"_s}, [this, runningText](bool succeeded) {
        Q_EMIT stepFinished(succeeded ? i18n("Runtimes nothing uses removed") : runningText, succeeded);
        if (succeeded) {
            succeed();
        } else {
            fail(i18n("the runtimes nothing uses couldn't be removed."));
        }
    });
}

void UninstallJob::runInUnit(const QStringList &arguments, const std::function<void(bool succeeded)> &next)
{
    // cancel() stops its unit (unit.h).
    const QString unit = u"zum-flatpak-uninstall-%1-%2"_s.arg(QCoreApplication::applicationPid()).arg(++m_unitCount);
    run(Command::inUnit(m_paths.systemdRun, unitArguments(m_paths, unit, arguments), m_paths.systemctl, unit, this),
        [next](bool succeeded, const QString &) {
            next(succeeded);
        });
}

}
