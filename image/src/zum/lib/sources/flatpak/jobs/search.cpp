#include "search.h"

#include "../../../core/command.h"

#include <KLocalizedString>

#include <QSet>
#include <QTimer>

using namespace Qt::StringLiterals;

namespace Flatpak
{

namespace
{

// What flatpak search printed: off a terminal, a line per app and branch,
// its columns separated by tabs; once per app. Finding nothing, it says so,
// in a line without them.
QList<SearchResult> parseResults(const QString &printed)
{
    QList<SearchResult> results;
    QSet<QString> ids;
    for (const QString &line : printed.split(u'\n', Qt::SkipEmptyParts)) {
        const QStringList columns = line.split(u'\t');
        if (columns.size() < 4 || ids.contains(columns.at(0))) {
            continue;
        }
        ids.insert(columns.at(0));
        results << SearchResult{
            .source = u"flatpak"_s,
            .id = columns.at(0),
            .name = columns.at(1),
            .version = columns.at(2),
            .description = columns.mid(3).join(u' '),
            .shortId = columns.at(0).section(u'.', -1),
        };
    }
    return results;
}

}

SearchJob::SearchJob(const QString &term, const Paths &paths, QObject *parent)
    : ::SearchJob(term, parent)
    , m_paths(paths)
{
}

void SearchJob::start()
{
    QTimer::singleShot(0, this, [this] {
        const QString runningText = i18n("Searching Flatpak...");
        Q_EMIT stepStarted(runningText);
        const QStringList arguments{u"search"_s, u"--system"_s, u"--columns=application,name,version,description"_s, m_term};
        run(Command::asUser(m_paths.flatpak, arguments, this), [this, runningText](bool succeeded, const QString &printed) {
            Q_EMIT stepFinished(succeeded ? i18n("Flatpak searched") : runningText, succeeded);
            if (succeeded) {
                m_results = parseResults(printed);
                succeed();
            } else {
                fail(i18n("Flatpak couldn't be searched."));
            }
        });
    });
}

QList<SearchResult> SearchJob::results() const
{
    return m_results;
}

}
