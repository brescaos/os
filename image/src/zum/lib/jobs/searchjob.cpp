#include "searchjob.h"

#include <algorithm>

SearchJob::SearchJob(const QString &term, QObject *parent)
    : Job(parent)
    , m_term(term)
{
}

namespace
{

// 0, text is term; 1, starts with it; 2, contains it; 3, none.
int matchRank(const QString &term, const QString &text)
{
    if (text.compare(term, Qt::CaseInsensitive) == 0) {
        return 0;
    }
    if (text.startsWith(term, Qt::CaseInsensitive)) {
        return 1;
    }
    return text.contains(term, Qt::CaseInsensitive) ? 2 : 3;
}

int matchRank(const QString &term, const SearchResult &result)
{
    return std::min(matchRank(term, result.name), matchRank(term, result.id));
}

}

QList<SearchResult> rankResults(const QString &term, QList<SearchResult> results)
{
    std::stable_sort(results.begin(), results.end(), [&term](const SearchResult &first, const SearchResult &second) {
        const int firstRank = matchRank(term, first);
        const int secondRank = matchRank(term, second);
        if (firstRank != secondRank) {
            return firstRank < secondRank;
        }
        if (first.name.size() != second.name.size()) {
            return first.name.size() < second.name.size();
        }
        return first.name.compare(second.name, Qt::CaseInsensitive) < 0;
    });
    return results;
}

QList<SearchResult> resultsCalled(const QString &term, const QList<SearchResult> &results)
{
    QList<SearchResult> called;
    for (const SearchResult &result : results) {
        for (const QString &text : {result.id, result.name, result.shortId}) {
            if (text.compare(term, Qt::CaseInsensitive) == 0) {
                called << result;
                break;
            }
        }
    }
    return called;
}
