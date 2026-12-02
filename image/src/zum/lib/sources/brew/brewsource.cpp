#include "brewsource.h"

#include "jobs/infojob.h"
#include "jobs/installformulajob.h"
#include "jobs/listfeaturedjob.h"
#include "jobs/listinstalledjob.h"
#include "jobs/searchjob.h"
#include "jobs/uninstallformulajob.h"
#include "jobs/updatejob.h"

using namespace Qt::StringLiterals;

QString BrewSource::id() const
{
    return u"brew"_s;
}

QString BrewSource::name() const
{
    return u"Homebrew"_s;
}

Source::Kind BrewSource::kind() const
{
    return Kind::TerminalTool;
}

QString BrewSource::themeIconName(const Package &) const
{
    return {};
}

bool BrewSource::isInstalled() const
{
    return Brew::isInstalled();
}

std::unique_ptr<SearchJob> BrewSource::createSearchJob(const QString &term) const
{
    return std::make_unique<Brew::SearchJob>(term);
}

std::unique_ptr<InfoJob> BrewSource::createInfoJob(const Package &package) const
{
    return std::make_unique<Brew::InfoJob>(package);
}

std::unique_ptr<ListInstalledJob> BrewSource::createListInstalledJob() const
{
    return std::make_unique<Brew::ListInstalledJob>();
}

std::unique_ptr<ListFeaturedJob> BrewSource::createListFeaturedJob(const QStringList &ids) const
{
    return std::make_unique<Brew::ListFeaturedJob>(ids);
}

std::unique_ptr<Job> BrewSource::createInstallJob(const Package &package) const
{
    return std::make_unique<Brew::InstallFormulaJob>(package);
}

std::unique_ptr<Job> BrewSource::createUninstallJob(const Package &package) const
{
    return std::make_unique<Brew::UninstallFormulaJob>(package);
}

std::unique_ptr<Job> BrewSource::createUpdateJob() const
{
    return std::make_unique<Brew::UpdateJob>();
}
