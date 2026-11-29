// What every job of Homebrew's adds to zum's (../../../core/job.h): its
// paths, running sandboxed as linuxbrew, finding linuxbrew and mounting its
// home. Run as root.
#pragma once

#include "../../../core/job.h"
#include "../checks.h"
#include "../paths.h"

#include <optional>

namespace Brew
{

class Job : public ::Job
{
    Q_OBJECT

protected:
    // Its sandboxed steps run in units named <unitPrefix>-<pid>-<n>.
    Job(const Paths &paths, const QString &unitPrefix, QObject *parent);

    // Runs program as linuxbrew, sandboxed, in a unit of its own, then next
    // with whether it exited with 0.
    void runSandboxed(const QString &program, const QStringList &arguments, const QStringList &environment,
                      const std::function<void(bool succeeded)> &next);

    // Looks linuxbrew up, then next with it, or with nothing if there's
    // none; fails the job if it isn't zum's (checks.h).
    void findAccount(const std::function<void(std::optional<Account>)> &next);

    // A step: mounts linuxbrew's home without setuid and checks it is, then
    // next; fails the job otherwise.
    void mountHome(const std::function<void()> &next);

    // What running an installed Homebrew takes: finds linuxbrew, checks its
    // home, mounts it (a step), then next if brew is there; fails the job
    // otherwise.
    void prepareHomebrew(const std::function<void()> &next);

    const Paths m_paths;

private:
    const QString m_unitPrefix;
    int m_unitCount = 0;
};

}
