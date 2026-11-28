// Installs one Homebrew for the whole system and enables brew (README.md):
// root creates the account linuxbrew, its home, mounts it without setuid and
// links the shim; everything of Homebrew runs as linuxbrew, sandboxed
// (../sandbox.h). A failure or cancel() removes what was installed.
#pragma once

#include "job.h"

namespace Brew
{

class InstallJob : public Job
{
    Q_OBJECT

public:
    explicit InstallJob(const Paths &paths = {}, QObject *parent = nullptr);

    void start() override;

    // Whether it installed Homebrew, not only enabled the one there was.
    bool hasInstalledHomebrew() const;

private:
    // The steps, in order (README.md).
    void checkFolders();
    void prepareAccount(const std::optional<Account> &linuxbrew);
    void createAccount();
    void prepareHome(const Account &linuxbrew);
    void mountHome();
    void installOrEnable();
    void removeUnfinishedInstallation();
    void downloadInstaller();
    void runInstaller();
    void removeInstaller();
    void turnAnalyticsOff();
    void runDoctor();
    void enableBrew();

    // What was installed, so that trying again starts afresh; linuxbrew and
    // its home stay, for next time.
    void undo(const std::function<void()> &done) override;

    bool m_isAccountCreated = false;
    bool m_hasStartedInstalling = false;
    bool m_hasInstalledHomebrew = false;
};

}
