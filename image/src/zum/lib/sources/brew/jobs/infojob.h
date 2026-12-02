// Finds out about a formula (brew info --json=v2), as the user, through the
// shim (brew/brew), from the index zum update keeps. Run as the user.
#pragma once

#include "../paths.h"
#include "../../../jobs/infojob.h"

namespace Brew
{

class InfoJob : public ::InfoJob
{
    Q_OBJECT

public:
    explicit InfoJob(const SearchResult &package, const Paths &paths = {}, QObject *parent = nullptr);

    void start() override;
    PackageInfo info() const override;

private:
    const Paths m_paths;
    PackageInfo m_info;
};

}
