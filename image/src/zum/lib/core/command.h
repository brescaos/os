// One program zum runs: as root, with nothing of root's environment, in a
// unit systemd-run starts for it (Homebrew's sandbox), or as the user, for a
// lookup (zum search). Never on the terminal: a session of its own, stdin
// /dev/null, stdout and stderr through one pipe, line by line; a user's
// stdout apart, as data.
#pragma once

#include <QObject>
#include <QProcess>
#include <QStringList>

class Command : public QObject
{
    Q_OBJECT

public:
    // program, a system one, as root.
    static Command *asRoot(const QString &program, const QStringList &arguments, QObject *parent);
    // systemdRun with systemdRunArguments, which start the unit unit
    // (unique while it runs); systemctl stops it.
    static Command *inUnit(const QString &systemdRun, const QStringList &systemdRunArguments, const QString &systemctl,
                           const QString &unit, QObject *parent);
    // program as the user zum runs as, or, run with sudo or pkexec, as the
    // user who ran it (invokingUserId(), with runuser), with the same
    // environment as root's and their HOME, run from it: its stdout is only
    // data (printed()), its stderr the output. Never as root: as root
    // without sudo or pkexec, the command line refuses first.
    static Command *asUser(const QString &program, const QStringList &arguments, QObject *parent);

    void start();
    // A command in a unit: the unit stops, and every process it started
    // with it; then finished. One as the user is terminated. One as root
    // runs to its end: it takes no time.
    void stop();

    // What it printed so far; a user's, once it has finished: its stdout.
    QString printed() const;

Q_SIGNALS:
    void output(const QString &line);
    // Whether it exited with 0. It deletes itself afterwards.
    void finished(bool succeeded);

private:
    Command(const QString &program, const QStringList &arguments, QObject *parent);
    void readLines(const QByteArray &printed);
    void finish(bool succeeded);

    QProcess m_process;
    QByteArray m_unfinishedLine;
    QString m_printed;
    QString m_systemctl;
    QString m_unit;
    bool m_isUsers = false;
    QByteArray m_standardOutput;
};
