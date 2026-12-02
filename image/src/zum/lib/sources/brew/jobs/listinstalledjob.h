// Lists the installed formulae (brew info --json=v2 --installed), as the
// user, through the shim (brew/brew). Run as the user.
#pragma once

#include "../paths.h"
#include "../../../jobs/listinstalledjob.h"

namespace Brew
{

class ListInstalledJob : public ::ListInstalledJob
{
    Q_OBJECT

public:
    explicit ListInstalledJob(const Paths &paths = {}, QObject *parent = nullptr);

    void start() override;
    QList<SearchResult> packages() const override;

private:
    const Paths m_paths;
    QList<SearchResult> m_packages;
};

}
