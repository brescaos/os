// Finds the featured formulae (featured.h) in one brew info --json=v2, as
// the user, through the shim (brew/brew), from the index zum update keeps.
// Run as the user, once Homebrew is installed.
#pragma once

#include "../../../core/featured.h"
#include "../paths.h"

namespace Brew
{

class ListFeaturedJob : public ::ListFeaturedJob
{
    Q_OBJECT

public:
    explicit ListFeaturedJob(const QStringList &ids, const Paths &paths = {}, QObject *parent = nullptr);

    void start() override;
    QList<FeaturedPackage> packages() const override;

private:
    const Paths m_paths;
    QList<FeaturedPackage> m_packages;
};

}
