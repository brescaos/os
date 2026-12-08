#include "uninstalljob.h"

#include "../unit.h"
#include "../../../core/command.h"

#include <KLocalizedString>

#include <QCoreApplication>
#include <QRegularExpression>
#include <QTimer>

#include <optional>

using namespace Qt::StringLiterals;

namespace
{

// The percent of a transaction's operations done when flatpak uninstall
// --assumeyes, off a terminal, starts one of several, "Uninstalling 2/3…":
// the ones before it. Any other line (one operation alone, "Uninstalling…",
// prints no count): none.
std::optional<int> operationsDonePercent(const QString &line)
{
    static const QRegularExpression operationLine(uR"(^Uninstalling (\d+)/(\d+)…)"_s);
    const QRegularExpressionMatch match = operationLine.match(line);
    if (!match.hasMatch()) {
        return std::nullopt;
    }
    const int operation = match.captured(1).toInt();
    const int operationCount = match.captured(2).toInt();
    if (operation < 1 || operation > operationCount) {
        return std::nullopt;
    }
    return (operation - 1) * 100 / operationCount;
}

}

namespace Flatpak
{

UninstallJob::UninstallJob(const Package &app, const Paths &paths, QObject *parent)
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
    const QStringList arguments{u"uninstall"_s, u"--system"_s, u"--assumeyes"_s, m_app.id};
    runInUnit(arguments, 0, [this, runningText](bool succeeded) {
        Q_EMIT stepFinished(succeeded ? i18n("%1 removed", m_app.name) : runningText, succeeded);
        if (succeeded) {
            setPercent(50);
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
    const QStringList arguments{u"uninstall"_s, u"--system"_s, u"--assumeyes"_s, u"--unused"_s};
    runInUnit(arguments, 50, [this, runningText](bool succeeded) {
        Q_EMIT stepFinished(succeeded ? i18n("Runtimes nothing uses removed") : runningText, succeeded);
        if (succeeded) {
            succeed();
        } else {
            fail(i18n("the runtimes nothing uses couldn't be removed."));
        }
    });
}

void UninstallJob::runInUnit(const QStringList &arguments, int firstPercent, const std::function<void(bool succeeded)> &next)
{
    // cancel() stops its unit (unit.h).
    const QString unit = u"zum-flatpak-uninstall-%1-%2"_s.arg(QCoreApplication::applicationPid()).arg(++m_unitCount);
    Command *command = Command::inUnit(m_paths.systemdRun, unitArguments(m_paths, unit, arguments), m_paths.systemctl, unit, this);
    connect(command, &Command::output, this, [this, firstPercent](const QString &line) {
        if (const std::optional<int> percent = operationsDonePercent(line)) {
            setPercent(firstPercent + *percent / 2);
        }
    });
    run(command, [next](bool succeeded, const QString &) {
        next(succeeded);
    });
}

}
