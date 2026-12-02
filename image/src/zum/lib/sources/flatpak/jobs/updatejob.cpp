#include "updatejob.h"

#include "../unit.h"
#include "../../../core/command.h"

#include <KLocalizedString>

#include <QCoreApplication>
#include <QTimer>

using namespace Qt::StringLiterals;

namespace Flatpak
{

UpdateJob::UpdateJob(const Paths &paths, QObject *parent)
    : ::Job(parent)
    , m_paths(paths)
{
}

void UpdateJob::start()
{
    QTimer::singleShot(0, this, [this] {
        const QString runningText = i18n("Updating Flatpak's catalog (flatpak update --appstream)...");
        Q_EMIT stepStarted(runningText);
        // cancel() stops its unit (unit.h).
        const QString unit = u"zum-flatpak-update-%1"_s.arg(QCoreApplication::applicationPid());
        const QStringList systemdRunArguments =
            unitArguments(m_paths, unit, {u"update"_s, u"--appstream"_s, u"--system"_s, u"--noninteractive"_s});
        run(Command::inUnit(m_paths.systemdRun, systemdRunArguments, m_paths.systemctl, unit, this),
            [this, runningText](bool succeeded, const QString &) {
                Q_EMIT stepFinished(succeeded ? i18n("Flatpak's catalog updated") : runningText, succeeded);
                if (succeeded) {
                    succeed();
                } else {
                    fail(i18n("Flatpak's catalog couldn't be updated."));
                }
            });
    });
}

}
