// Removes Homebrew and everything installed with it, for every user: what
// InstallJob did, undone in the reverse order. Only what's zum's: it checks
// everything first, and fails before touching anything if the account
// linuxbrew or its home isn't zum's, or linuxbrew is running something. What
// isn't there any more is skipped: it also removes an unfinished
// installation.
#pragma once

#include "job.h"

namespace Brew
{

class UninstallJob : public Job
{
    Q_OBJECT

public:
    explicit UninstallJob(const Paths &paths = {}, QObject *parent = nullptr);

    void start() override;

private:
    // The steps, in order.
    void checkFolders();
    void checkHome(const std::optional<Account> &linuxbrew);
    void checkProcesses();
    void disableBrew();
    void removeHomebrew();
    void unmountHome();
    void removeHome();
    void removeAccount();
    void finishUninstalling();

    bool m_hasAccount = false;
    bool m_hasHome = false;
    bool m_hasRemovedSomething = false;
};

}
