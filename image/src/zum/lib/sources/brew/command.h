// One program zum runs for Homebrew: as root, with nothing of root's
// environment, or as linuxbrew in its sandbox (sandbox.h). Never on the
// terminal: a session of its own, stdin /dev/null, stdout and stderr through
// one pipe, line by line.
#pragma once

#include "paths.h"

#include <QObject>
#include <QProcess>
#include <QStringList>

namespace Brew
{

class Command : public QObject
{
    Q_OBJECT

public:
    // program, a system one, as root.
    static Command *asRoot(const QString &program, const QStringList &arguments, QObject *parent);
    // program as linuxbrew, sandboxed, in the unit unit (unique while it
    // runs), with environment's KEY=VALUE besides the sandbox's own.
    static Command *sandboxed(const Paths &paths, const QString &unit, const QString &program, const QStringList &arguments,
                              const QStringList &environment, QObject *parent);

    void start();
    // A sandboxed command's unit stops, and every process it started with
    // it; then finished. One as root runs to its end: it takes no time.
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

}
