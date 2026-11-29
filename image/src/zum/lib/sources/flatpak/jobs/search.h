// Searches the catalogs of the system's Flatpak remotes (flatpak search
// --system), which zum update keeps, as the user. Run as the user.
#pragma once

#include "../../../core/search.h"
#include "../paths.h"

namespace Flatpak
{

class SearchJob : public ::SearchJob
{
    Q_OBJECT

public:
    explicit SearchJob(const QString &term, const Paths &paths = {}, QObject *parent = nullptr);

    void start() override;
    QList<SearchResult> results() const override;

private:
    const Paths m_paths;
    QList<SearchResult> m_results;
};

}
