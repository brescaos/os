// One program zum runs: as root, with nothing of root's environment, or in a
// unit systemd-run starts for it (Homebrew's sandbox). Never on the
// terminal: a session of its own, stdin /dev/null, stdout and stderr through
// one pipe, line by line.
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

    void start();
    // A command in a unit: the unit stops, and every process it started
    // with it; then finished. One as root runs to its end: it takes no time.
    void stop();

    // What it printed so far.
    QString printed() const;

Q_SIGNALS:
    void output(const QString &line);
    // Whether it exited with 0. It deletes itself afterwards.
    void finished(bool succeeded);

private:
    Command(const QString &program, const QStringList &arguments, QObject *parent);
    void readOutput();
    void finish(bool succeeded);

    QProcess m_process;
    QByteArray m_unfinishedLine;
    QString m_printed;
    QString m_systemctl;
    QString m_unit;
};
