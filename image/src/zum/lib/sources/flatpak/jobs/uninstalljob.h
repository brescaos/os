// Removes an app from the system's Flatpak installation (flatpak uninstall
// --system), then the runtimes nothing uses any more (--unused), as root,
// which doesn't go through polkit, each in a unit of its own. What the app
// keeps in each user's home (~/.var/app/<id>) stays. Its percent
// (KJob::percent()): the app's removal is its first half, the runtimes' its
// second, each from the operations flatpak has started. Run as root.
#pragma once

#include "../paths.h"
#include "../../../core/job.h"
#include "../../../packages/package.h"

namespace Flatpak
{

class UninstallJob : public ::Job
{
    Q_OBJECT

public:
    // app, as listing what's installed found it.
    explicit UninstallJob(const Package &app, const Paths &paths = {}, QObject *parent = nullptr);

    void start() override;

private:
    // The steps, in order.
    void removeApp();
    void removeUnusedRuntimes();
    // Runs flatpak with arguments in a unit of its own, then next with
    // whether it exited with 0. As flatpak starts each operation, the job's
    // percent is firstPercent and half the transaction's done.
    void runInUnit(const QStringList &arguments, int firstPercent, const std::function<void(bool succeeded)> &next);

    const Package m_app;
    const Paths m_paths;
    int m_unitCount = 0;
};

}
