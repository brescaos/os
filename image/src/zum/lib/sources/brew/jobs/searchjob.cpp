#include "searchjob.h"

#include "../../../core/command.h"

#include <KLocalizedString>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QTimer>

using namespace Qt::StringLiterals;

namespace Brew
{

namespace
{

// The formulae brew search printed, one per line, a tap's with its name
// (user/tap/name), maybe after it a mark ("(deprecated)"): of each line
// that isn't indented, its first word if it's a formula's name. Nothing
// else it may print (a hint, "If you meant…", its commands indented).
QStringList formulaNames(const QString &printed)
{
    static const QRegularExpression formulaName(u"^[a-z0-9][a-z0-9@+._/-]*$"_s);
    QStringList names;
    for (const QString &line : printed.split(u'\n', Qt::SkipEmptyParts)) {
        if (line.front().isSpace()) {
            continue;
        }
        const QString name = line.section(u' ', 0, 0);
        if (formulaName.match(name).hasMatch()) {
            names << name;
        }
    }
    return names;
}

}

SearchJob::SearchJob(const QString &term, const Paths &paths, QObject *parent)
    : ::SearchJob(term, parent)
    , m_paths(paths)
    , m_runningText(i18n("Searching Homebrew..."))
{
    connect(this, &Job::output, this, [this](const QString &line) {
        m_lastOutputLine = line;
    });
}

void SearchJob::start()
{
    QTimer::singleShot(0, this, [this] {
        Q_EMIT stepStarted(m_runningText);
        run(Command::asUser(m_paths.shim, {u"search"_s, u"--formula"_s, m_term}, this),
            [this](bool succeeded, const QString &printed) {
                // Finding nothing, brew fails, saying so.
                if (!succeeded && m_lastOutputLine.startsWith(u"Error: No formulae found"_s)) {
                    finishSearch({});
                } else if (!succeeded) {
                    failSearch();
                } else {
                    describe(formulaNames(printed));
                }
            });
    });
}

QList<SearchResult> SearchJob::results() const
{
    return m_results;
}

void SearchJob::describe(const QStringList &names)
{
    if (names.isEmpty()) {
        finishSearch({});
        return;
    }
    run(Command::asUser(m_paths.shim, QStringList{u"info"_s, u"--json=v2"_s, u"--formula"_s} + names, this),
        [this](bool succeeded, const QString &printed) {
            const QJsonDocument info = QJsonDocument::fromJson(printed.toUtf8());
            if (!succeeded || !info.isObject()) {
                failSearch();
                return;
            }
            QList<SearchResult> results;
            for (const QJsonValue &formula : info[u"formulae"_s].toArray()) {
                results << SearchResult{
                    .source = u"brew"_s,
                    .id = formula[u"full_name"_s].toString(),
                    .name = formula[u"name"_s].toString(),
                    .version = formula[u"versions"_s][u"stable"_s].toString(),
                    .description = formula[u"desc"_s].toString(),
                };
            }
            finishSearch(results);
        });
}

void SearchJob::finishSearch(const QList<SearchResult> &results)
{
    m_results = results;
    Q_EMIT stepFinished(i18n("Homebrew searched"), true);
    succeed();
}

void SearchJob::failSearch()
{
    Q_EMIT stepFinished(m_runningText, false);
    fail(i18n("Homebrew couldn't be searched."));
}

}
