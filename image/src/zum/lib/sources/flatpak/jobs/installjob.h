// Installs an app of the system's Flatpak remote (flatpak install --system),
// with the runtimes it needs, as root, which doesn't go through polkit, in a
// unit of its own. Run as root.
#pragma once

#include "../paths.h"
#include "../../../core/job.h"
#include "../../../jobs/searchjob.h"

namespace Flatpak
{

class InstallJob : public ::Job
{
    Q_OBJECT

public:
    // app, as searching Flatpak found it.
    explicit InstallJob(const SearchResult &app, const Paths &paths = {}, QObject *parent = nullptr);

    void start() override;

private:
    const SearchResult m_app;
    const Paths m_paths;
};

}
