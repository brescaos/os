// Installs one Homebrew for the whole system and enables brew (README.md):
// root creates the account linuxbrew, its home and the link to the shim;
// everything of Homebrew runs as linuxbrew, sandboxed (../sandbox.h). Run as
// root.
#pragma once

#include "../paths.h"

#include <KJob>

#include <QPointer>
#include <QStringList>

#include <functional>

namespace Brew
{

class Command;

class InstallJob : public KJob
{
    Q_OBJECT

public:
    explicit InstallJob(const Paths &paths = {}, QObject *parent = nullptr);

    void start() override;

    // Stops the running step, removes what was installed, and finishes
    // with KilledJobError. Not kill(): removing it takes time.
    void cancel();

Q_SIGNALS:
    // A step that shows: what it's doing while it runs, then what it did, or
    // the same text with succeeded false.
    void stepStarted(const QString &text);
    void stepFinished(const QString &text, bool succeeded);
    // Something to look at that isn't a failure.
    void warning(const QString &text);
    // Every line the commands print, as they print it.
    void output(const QString &line);

private:
    // The steps, in order (README.md).
    void checkFolders();
    void lookUpAccount();
    void checkAccount(const QString &passwdEntry);
    void createAccount();
    void checkWheel(uid_t uid, gid_t gid);
    void prepareHome();
    void protectHome();
    void installOrEnable();
    void removeUnfinishedInstallation();
    void downloadInstaller();
    void runInstaller();
    void removeInstaller();
    void turnAnalyticsOff();
    void runDoctor();
    void enableBrew();

    // Runs command, its output the job's, then next with whether it exited
    // with 0 and what it printed; or ends the job if it was cancelled.
    void run(Command *command, const std::function<void(bool succeeded, const QString &printed)> &next);
    // The same with program as root (Command::asRoot).
    void run(const QString &program, const QStringList &arguments,
             const std::function<void(bool succeeded, const QString &printed)> &next);
    // The same with program as linuxbrew, sandboxed, in a unit of its own.
    void runSandboxed(const QString &program, const QStringList &arguments, const QStringList &environment,
                      const std::function<void(bool succeeded)> &next);
    // Ends the job with errorText, after removing what was installed if it
    // started installing.
    void fail(const QString &errorText, int error = UserDefinedError);

    const Paths m_paths;
    // What cancel() stops.
    QPointer<Command> m_runningCommand;
    int m_unitCount = 0;
    uid_t m_accountUid = 0;
    bool m_isAccountCreated = false;
    bool m_hasStartedInstalling = false;
    bool m_isCancelled = false;
    // Its result on the way: what's cancelled or fails from then on is the
    // cleanup's, and doesn't end it again.
    bool m_isFinishing = false;
};

}
