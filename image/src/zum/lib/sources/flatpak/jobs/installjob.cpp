#include "installjob.h"

#include "../unit.h"
#include "../../../core/command.h"

#include <KLocalizedString>

#include <QCoreApplication>
#include <QTimer>

using namespace Qt::StringLiterals;

namespace Flatpak
{

InstallJob::InstallJob(const SearchResult &app, const Paths &paths, QObject *parent)
    : ::Job(parent)
    , m_app(app)
    , m_paths(paths)
{
}

void InstallJob::start()
{
    QTimer::singleShot(0, this, [this] {
        const QString runningText = i18n("Installing %1 (%2) with Flatpak...", m_app.name, m_app.id);
        Q_EMIT stepStarted(runningText);
        // cancel() stops its unit (unit.h).
        const QString unit = u"zum-flatpak-install-%1"_s.arg(QCoreApplication::applicationPid());
        const QStringList systemdRunArguments =
            unitArguments(m_paths, unit, {u"install"_s, u"--system"_s, u"--noninteractive"_s, remote, m_app.id});
        run(Command::inUnit(m_paths.systemdRun, systemdRunArguments, m_paths.systemctl, unit, this),
            [this, runningText](bool succeeded, const QString &) {
                Q_EMIT stepFinished(succeeded ? i18n("%1 installed", m_app.name) : runningText, succeeded);
                if (succeeded) {
                    succeed();
                } else {
                    fail(i18n("%1 couldn't be installed.", m_app.name));
                }
            });
    });
}

}
