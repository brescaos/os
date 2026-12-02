// Lists the apps installed in the system's Flatpak installation (flatpak
// list --system --app), as the user. Run as the user.
#pragma once

#include "../paths.h"
#include "../../../jobs/listinstalledjob.h"

namespace Flatpak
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
