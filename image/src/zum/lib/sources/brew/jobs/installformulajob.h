// Installs a formula (brew install), as linuxbrew, sandboxed, after the same
// checks as updating the catalog. Not InstallJob: that one installs Homebrew.
// Run as root.
#pragma once

#include "job.h"
#include "../../../jobs/searchjob.h"

namespace Brew
{

class InstallFormulaJob : public Job
{
    Q_OBJECT

public:
    // formula, as searching Homebrew found it.
    explicit InstallFormulaJob(const SearchResult &formula, const Paths &paths = {}, QObject *parent = nullptr);

    void start() override;

private:
    void installFormula();

    const SearchResult m_formula;
};

}
