#include "ranking.h"

#include <algorithm>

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

int matchRank(const QString &term, const Package &package)
{
    return std::min(matchRank(term, package.name), matchRank(term, package.id));
}

}

QList<Package> rankPackages(const QString &term, QList<Package> packages)
{
    std::stable_sort(packages.begin(), packages.end(), [&term](const Package &first, const Package &second) {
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
    return packages;
}

QList<Package> packagesCalled(const QString &term, const QList<Package> &packages)
{
    QList<Package> called;
    for (const Package &package : packages) {
        for (const QString &text : {package.id, package.name, package.shortId}) {
            if (text.compare(term, Qt::CaseInsensitive) == 0) {
                called << package;
                break;
            }
        }
    }
    return called;
}
