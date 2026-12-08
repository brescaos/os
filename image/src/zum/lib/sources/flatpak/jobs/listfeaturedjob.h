// Finds the featured apps (listfeaturedjob.h) in the remote's AppStream catalog,
// read in a thread of its own: their name, summary, version and icon; then
// which are installed (flatpak list --system --app). Run as the user.
#pragma once

#include "../paths.h"
#include "../../../jobs/listfeaturedjob.h"

#include <QFutureWatcher>

namespace Flatpak
{

class ListFeaturedJob : public ::ListFeaturedJob
{
    Q_OBJECT

public:
    explicit ListFeaturedJob(const QStringList &ids, const Paths &paths = {}, QObject *parent = nullptr);

    void start() override;
    QList<FeaturedPackage> packages() const override;

private:
    void findInstalled();

    const Paths m_paths;
    QList<FeaturedPackage> m_packages;
    QFutureWatcher<QList<FeaturedPackage>> m_catalogWatcher;
};

}
