#include "update.h"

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
        // In a unit of its own, so that cancel() stops it and everything it
        // started: it downloads, and can take a while.
        const QString unit = u"zum-flatpak-update-%1"_s.arg(QCoreApplication::applicationPid());
        const QStringList systemdRunArguments{
            u"--unit="_s + unit,
            u"--pipe"_s,
            u"--wait"_s,
            u"--collect"_s,
            u"--quiet"_s,
            u"--property=WorkingDirectory=/"_s,
            u"--setenv=PATH=/usr/bin:/usr/sbin"_s,
            u"--setenv=LANG=C.UTF-8"_s,
            u"--"_s,
            m_paths.flatpak,
            u"update"_s,
            u"--appstream"_s,
            u"--system"_s,
            u"--noninteractive"_s,
        };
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
