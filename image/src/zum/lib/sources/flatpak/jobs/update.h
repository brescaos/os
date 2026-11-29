// Updates the catalog of the system's Flatpak remotes (flatpak update
// --appstream), as root, which doesn't go through polkit. Creates Flatpak's
// repository first if there isn't one yet, with the remotes the system ships.
// Run as root.
#pragma once

#include "../../../core/job.h"
#include "../paths.h"

namespace Flatpak
{

class UpdateJob : public ::Job
{
    Q_OBJECT

public:
    explicit UpdateJob(const Paths &paths = {}, QObject *parent = nullptr);

    void start() override;

private:
    const Paths m_paths;
};

}
