#include "command.h"

#include "invokinguser.h"

#include <QFile>

#include <optional>
#include <pwd.h>
#include <unistd.h>

using namespace Qt::StringLiterals;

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

Command *Command::inUnit(const QString &systemdRun, const QStringList &systemdRunArguments, const QString &systemctl,
                         const QString &unit, QObject *parent)
{
    auto *command = new Command(systemdRun, systemdRunArguments, parent);
    command->m_systemctl = systemctl;
    command->m_unit = unit;
    return command;
}

Command *Command::asUser(const QString &program, const QStringList &arguments, QObject *parent)
{
    QString home = qEnvironmentVariable("HOME");
    Command *command = nullptr;
    // As root, the user who ran zum through sudo or pkexec; never root itself.
    const std::optional<uid_t> invokingUid = invokingUserId();
    const passwd *invokingUser = invokingUid && *invokingUid != 0 ? getpwuid(*invokingUid) : nullptr;
    if (invokingUser) {
        home = QFile::decodeName(invokingUser->pw_dir);
        command = new Command(u"/usr/sbin/runuser"_s,
                              QStringList{u"-u"_s, QString::fromLocal8Bit(invokingUser->pw_name), u"--"_s, program} + arguments, parent);
    } else {
        command = new Command(program, arguments, parent);
    }
    command->m_isUsers = true;
    QProcessEnvironment environment = fixedEnvironment();
    environment.insert(u"HOME"_s, home);
    command->m_process.setProcessEnvironment(environment);
    // Not zum's working folder: pkexec starts zum in root's home, which the
    // user can't read, and Homebrew refuses to run there.
    command->m_process.setWorkingDirectory(home);
    command->m_process.setProcessChannelMode(QProcess::SeparateChannels);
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
    connect(&m_process, &QProcess::readyReadStandardOutput, this, [this] {
        if (m_isUsers) {
            m_standardOutput += m_process.readAllStandardOutput();
        } else {
            readLines(m_process.readAllStandardOutput());
        }
    });
    // Only a user's: root's goes with its stdout.
    connect(&m_process, &QProcess::readyReadStandardError, this, [this] {
        readLines(m_process.readAllStandardError());
    });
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
    if (m_isUsers) {
        m_process.terminate();
        return;
    }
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

void Command::readLines(const QByteArray &printed)
{
    m_unfinishedLine += printed;
    qsizetype end;
    while ((end = m_unfinishedLine.indexOf('\n')) >= 0) {
        const QString line = QString::fromUtf8(m_unfinishedLine.left(end));
        m_unfinishedLine.remove(0, end + 1);
        if (!m_isUsers) {
            m_printed += line + u'\n';
        }
        Q_EMIT output(line);
    }
}

void Command::finish(bool succeeded)
{
    if (m_isUsers) {
        m_standardOutput += m_process.readAllStandardOutput();
        m_printed = QString::fromUtf8(m_standardOutput);
        readLines(m_process.readAllStandardError());
    } else {
        readLines(m_process.readAllStandardOutput());
    }
    if (!m_unfinishedLine.isEmpty()) {
        const QString line = QString::fromUtf8(m_unfinishedLine);
        m_unfinishedLine.clear();
        if (!m_isUsers) {
            m_printed += line;
        }
        Q_EMIT output(line);
    }
    Q_EMIT finished(succeeded);
    deleteLater();
}
