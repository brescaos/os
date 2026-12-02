#include "listfeaturedjob.h"

#include "../../../core/command.h"

#include <KLocalizedString>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTimer>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Brew
{

ListFeaturedJob::ListFeaturedJob(const QStringList &ids, const Paths &paths, QObject *parent)
    : ::ListFeaturedJob(ids, parent)
    , m_paths(paths)
{
}

void ListFeaturedJob::start()
{
    QTimer::singleShot(0, this, [this] {
        // brew info without a formula lists what's installed.
        if (m_ids.isEmpty()) {
            succeed();
            return;
        }
        const QStringList arguments = QStringList{u"info"_s, u"--json=v2"_s, u"--formula"_s} + m_ids;
        run(Command::asUser(m_paths.shim, arguments, this), [this](bool succeeded, const QString &printed) {
            const QJsonValue formulae = QJsonDocument::fromJson(printed.toUtf8())[u"formulae"_s];
            if (!succeeded || !formulae.isArray()) {
                fail(i18n("Homebrew couldn't say what its featured formulae are."));
                return;
            }
            for (const QJsonValue &formula : formulae.toArray()) {
                const QString name = formula[u"name"_s].toString();
                const SearchResult package{.source = u"brew"_s,
                                           .id = name,
                                           .name = name,
                                           .version = formula[u"versions"_s][u"stable"_s].toString(),
                                           .description = formula[u"desc"_s].toString(),
                                           .shortId = {}};
                m_packages.append({.package = package, .iconPath = {}, .isInstalled = !formula[u"installed"_s].toArray().isEmpty()});
            }
            std::ranges::sort(m_packages, {}, [this](const FeaturedPackage &formula) {
                return m_ids.indexOf(formula.package.id);
            });
            succeed();
        });
    });
}

QList<FeaturedPackage> ListFeaturedJob::packages() const
{
    return m_packages;
}

}
