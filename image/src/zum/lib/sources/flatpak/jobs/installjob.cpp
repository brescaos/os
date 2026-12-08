#include "installjob.h"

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

// The transaction's percent in a progress line of flatpak install
// --assumeyes off a terminal, "Installing 1/2… ███ 23%  1.2 MB/s" (the
// operation's number and how many there are, absent if there's one): the
// operations before it whole, and its own percent. Any other line: none.
std::optional<int> transactionPercent(const QString &line)
{
    static const QRegularExpression progressLine(uR"(^\S+(?: (\d+)/(\d+))?… .*?(\d{1,3})%(?:\s|$))"_s);
    const QRegularExpressionMatch match = progressLine.match(line);
    if (!match.hasMatch()) {
        return std::nullopt;
    }
    const int operationPercent = match.captured(3).toInt();
    if (operationPercent > 100) {
        return std::nullopt;
    }
    if (!match.hasCaptured(1)) {
        return operationPercent;
    }
    const int operation = match.captured(1).toInt();
    const int operationCount = match.captured(2).toInt();
    if (operation < 1 || operation > operationCount) {
        return std::nullopt;
    }
    return ((operation - 1) * 100 + operationPercent) / operationCount;
}

}

namespace Flatpak
{

InstallJob::InstallJob(const Package &app, const Paths &paths, QObject *parent)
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
            unitArguments(m_paths, unit, {u"install"_s, u"--system"_s, u"--assumeyes"_s, remote, m_app.id});
        Command *command = Command::inUnit(m_paths.systemdRun, systemdRunArguments, m_paths.systemctl, unit, this);
        connect(command, &Command::output, this, [this](const QString &line) {
            if (const std::optional<int> percent = transactionPercent(line)) {
                setPercent(*percent);
            }
        });
        run(command, [this, runningText](bool succeeded, const QString &) {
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
