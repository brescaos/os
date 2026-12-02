#include "listinstalledjob.h"

#include "../../../core/command.h"

#include <KLocalizedString>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTimer>

using namespace Qt::StringLiterals;

namespace Brew
{

ListInstalledJob::ListInstalledJob(const Paths &paths, QObject *parent)
    : ::ListInstalledJob(parent)
    , m_paths(paths)
{
}

void ListInstalledJob::start()
{
    QTimer::singleShot(0, this, [this] {
        const QString runningText = i18n("Listing what Homebrew has installed...");
        Q_EMIT stepStarted(runningText);
        const QStringList arguments{u"info"_s, u"--json=v2"_s, u"--installed"_s};
        run(Command::asUser(m_paths.shim, arguments, this), [this, runningText](bool succeeded, const QString &printed) {
            const QJsonDocument info = QJsonDocument::fromJson(printed.toUtf8());
            if (!succeeded || !info.isObject()) {
                Q_EMIT stepFinished(runningText, false);
                fail(i18n("Homebrew couldn't list what it has installed."));
                return;
            }
            for (const QJsonValue &formula : info[u"formulae"_s].toArray()) {
                m_packages << SearchResult{
                    .source = u"brew"_s,
                    .id = formula[u"full_name"_s].toString(),
                    .name = formula[u"name"_s].toString(),
                    .version = formula[u"installed"_s][0][u"version"_s].toString(),
                    .description = formula[u"desc"_s].toString(),
                    .shortId = {},
                };
            }
            Q_EMIT stepFinished(i18n("Homebrew's installed formulae listed"), true);
            succeed();
        });
    });
}

QList<SearchResult> ListInstalledJob::packages() const
{
    return m_packages;
}

}
