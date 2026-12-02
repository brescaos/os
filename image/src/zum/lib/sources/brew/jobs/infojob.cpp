#include "infojob.h"

#include "../../../core/command.h"

#include <KLocalizedString>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTimer>

using namespace Qt::StringLiterals;

namespace Brew
{

InfoJob::InfoJob(const SearchResult &package, const Paths &paths, QObject *parent)
    : ::InfoJob(package, parent)
    , m_paths(paths)
{
}

void InfoJob::start()
{
    QTimer::singleShot(0, this, [this] {
        const QString runningText = i18n("Looking %1 up in Homebrew...", m_package.id);
        Q_EMIT stepStarted(runningText);
        const QStringList arguments{u"info"_s, u"--json=v2"_s, u"--formula"_s, m_package.id};
        run(Command::asUser(m_paths.shim, arguments, this), [this, runningText](bool succeeded, const QString &printed) {
            const QJsonValue formula = QJsonDocument::fromJson(printed.toUtf8())[u"formulae"_s][0];
            if (!succeeded || !formula.isObject()) {
                Q_EMIT stepFinished(runningText, false);
                fail(i18n("Homebrew couldn't say what %1 is.", m_package.id));
                return;
            }
            m_info.package = m_package;
            m_info.package.version = formula[u"versions"_s][u"stable"_s].toString();
            m_info.package.description = formula[u"desc"_s].toString();
            m_info.isInstalled = !formula[u"installed"_s].toArray().isEmpty();
            m_info.installedVersion = formula[u"installed"_s][0][u"version"_s].toString();
            if (m_info.isInstalled && formula[u"outdated"_s].isBool()) {
                m_info.isUpdateAvailable = formula[u"outdated"_s].toBool();
            }
            m_info.license = formula[u"license"_s].toString();
            m_info.homepage = formula[u"homepage"_s].toString();
            for (const QJsonValue &dependency : formula[u"dependencies"_s].toArray()) {
                m_info.dependencies << dependency.toString();
            }
            Q_EMIT stepFinished(i18n("%1 looked up in Homebrew", m_package.id), true);
            succeed();
        });
    });
}

PackageInfo InfoJob::info() const
{
    return m_info;
}

}
