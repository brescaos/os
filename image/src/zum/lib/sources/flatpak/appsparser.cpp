#include "appsparser.h"

#include <QSet>

using namespace Qt::StringLiterals;

namespace Flatpak
{

QList<SearchResult> parseApps(const QString &printed)
{
    QList<SearchResult> apps;
    QSet<QString> ids;
    for (const QString &line : printed.split(u'\n', Qt::SkipEmptyParts)) {
        const QStringList columns = line.split(u'\t');
        if (columns.size() < 4 || ids.contains(columns.at(0))) {
            continue;
        }
        ids.insert(columns.at(0));
        apps << SearchResult{
            .source = u"flatpak"_s,
            .id = columns.at(0),
            .name = columns.at(1),
            .version = columns.at(2),
            .description = columns.mid(3).join(u' '),
            .shortId = columns.at(0).section(u'.', -1),
        };
    }
    return apps;
}

}
