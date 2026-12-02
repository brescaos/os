// Searches Homebrew's formulae (brew search, then brew info --json for what
// it found: two runs of brew, whatever it finds), as the user, through the
// shim (brew/brew), from the index zum update keeps. Run as the user.
#pragma once

#include "../paths.h"
#include "../../../jobs/searchjob.h"

namespace Brew
{

class SearchJob : public ::SearchJob
{
    Q_OBJECT

public:
    explicit SearchJob(const QString &term, const Paths &paths = {}, QObject *parent = nullptr);

    void start() override;
    QList<SearchResult> results() const override;

private:
    // The steps, in order.
    void describe(const QStringList &names);
    void finishSearch(const QList<SearchResult> &results);
    void failSearch();

    const Paths m_paths;
    const QString m_runningText;
    QString m_lastOutputLine;
    QList<SearchResult> m_results;
};

}
