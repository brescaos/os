// Removes a formula (brew uninstall), then the formulae nothing needs any
// more (brew autoremove), as linuxbrew, sandboxed, after the same checks as
// updating the catalog. Not UninstallJob: that one removes Homebrew. Run as
// root.
#pragma once

#include "job.h"
#include "../../../jobs/searchjob.h"

namespace Brew
{

class UninstallFormulaJob : public Job
{
    Q_OBJECT

public:
    // formula, as listing what's installed found it.
    explicit UninstallFormulaJob(const SearchResult &formula, const Paths &paths = {}, QObject *parent = nullptr);

    void start() override;

private:
    // The steps, in order.
    void removeFormula();
    void removeUnneededFormulae();

    const SearchResult m_formula;
};

}
