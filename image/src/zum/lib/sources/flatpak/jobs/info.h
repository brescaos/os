// Finds out about an app of the system's Flatpak remote, as the user: what
// it is and the runtime it needs, its dependency (flatpak remote-info),
// whether it's installed, and an update there if its commit isn't the
// remote's (flatpak info), then
// its website, from the remote's AppStream catalog, read in a thread of its
// own. Run as the user.
#pragma once

#include "../../../core/info.h"
#include "../paths.h"

#include <QFutureWatcher>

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
    void findInstalledVersion(const QString &remoteCommit);
    void findHomepage();

    const Paths m_paths;
    PackageInfo m_info;
    QFutureWatcher<QString> m_homepageWatcher;
};

}
