#include "command.h"

#include "sandbox.h"

#include <unistd.h>

using namespace Qt::StringLiterals;

namespace Brew
{

namespace
{

// What root runs gets nothing of root's environment: what it runs is fixed.
QProcessEnvironment fixedEnvironment()
{
    QProcessEnvironment environment;
    environment.insert(u"PATH"_s, u"/usr/bin:/usr/sbin"_s);
    environment.insert(u"LANG"_s, u"C.UTF-8"_s);
    return environment;
}

}

Command *Command::asRoot(const QString &program, const QStringList &arguments, QObject *parent)
{
    return new Command(program, arguments, parent);
}

Command *Command::sandboxed(const Paths &paths, const QString &unit, const QString &program, const QStringList &arguments,
                            const QStringList &environment, QObject *parent)
{
    auto *command = new Command(paths.systemdRun, sandboxArguments(paths, unit, program, arguments, environment), parent);
    command->m_systemctl = paths.systemctl;
    command->m_unit = unit;
    return command;
}

Command::Command(const QString &program, const QStringList &arguments, QObject *parent)
    : QObject(parent)
{
    m_process.setProgram(program);
    m_process.setArguments(arguments);
    m_process.setProcessEnvironment(fixedEnvironment());
    m_process.setStandardInputFile(QProcess::nullDevice());
    m_process.setProcessChannelMode(QProcess::MergedChannels);
    // A session of its own: the terminal's Ctrl+C reaches only zum, which
    // cancels the job, and nothing it runs can reach the terminal.
    m_process.setChildProcessModifier([] {
        setsid();
    });
    connect(&m_process, &QProcess::readyReadStandardOutput, this, &Command::readOutput);
    connect(&m_process, &QProcess::finished, this, [this](int exitCode, QProcess::ExitStatus exitStatus) {
        finish(exitStatus == QProcess::NormalExit && exitCode == 0);
    });
    connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        // Otherwise finished follows.
        if (error == QProcess::FailedToStart) {
            finish(false);
        }
    });
}

void Command::start()
{
    m_process.start();
}

void Command::stop()
{
    if (m_unit.isEmpty()) {
        return;
    }
    // Not waited for: the command finishes when its unit is gone.
    QProcess systemctl;
    systemctl.setProgram(m_systemctl);
    systemctl.setArguments({u"stop"_s, m_unit});
    systemctl.setProcessEnvironment(fixedEnvironment());
    systemctl.setStandardInputFile(QProcess::nullDevice());
    systemctl.startDetached();
}

QString Command::printed() const
{
    return m_printed;
}

void Command::readOutput()
{
    m_unfinishedLine += m_process.readAllStandardOutput();
    qsizetype end;
    while ((end = m_unfinishedLine.indexOf('\n')) >= 0) {
        const QString line = QString::fromUtf8(m_unfinishedLine.left(end));
        m_unfinishedLine.remove(0, end + 1);
        m_printed += line + u'\n';
        Q_EMIT output(line);
    }
}

void Command::finish(bool succeeded)
{
    readOutput();
    if (!m_unfinishedLine.isEmpty()) {
        const QString line = QString::fromUtf8(m_unfinishedLine);
        m_unfinishedLine.clear();
        m_printed += line;
        Q_EMIT output(line);
    }
    Q_EMIT finished(succeeded);
    deleteLater();
}

}
