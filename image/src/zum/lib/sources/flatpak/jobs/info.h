// Finds out about an app of the system's Flatpak remote, as the user: what
// it is (flatpak remote-info), then whether it's installed (flatpak info).
// Run as the user.
#pragma once

#include "../../../core/info.h"
#include "../paths.h"

namespace Flatpak
{

class InfoJob : public ::InfoJob
{
    Q_OBJECT

public:
    explicit InfoJob(const SearchResult &package, const Paths &paths = {}, QObject *parent = nullptr);

    void start() override;
    PackageInfo info() const override;

private:
    // The steps, in order.
    void findInstalledVersion();

    const Paths m_paths;
    PackageInfo m_info;
};

}
