#include "searchjob.h"

#include "../appsparser.h"
#include "../../../core/command.h"

#include <KLocalizedString>

#include <QTimer>

using namespace Qt::StringLiterals;

namespace Flatpak
{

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
                m_results = parseApps(printed);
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
