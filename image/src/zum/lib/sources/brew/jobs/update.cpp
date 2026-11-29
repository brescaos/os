#include "update.h"

#include <KLocalizedString>

#include <QFileInfo>
#include <QTimer>

using namespace Qt::StringLiterals;

namespace Brew
{

namespace
{

QString notInstalledError()
{
    return i18n("Homebrew isn't installed. An administrator can install it with: sudo zum source install brew");
}

}

UpdateJob::UpdateJob(const Paths &paths, QObject *parent)
    : Job(paths, u"zum-brew-update"_s, parent)
{
}

void UpdateJob::start()
{
    QTimer::singleShot(0, this, [this] {
        findAccount([this](const std::optional<Account> &linuxbrew) {
            checkAccount(linuxbrew);
        });
    });
}

void UpdateJob::checkAccount(const std::optional<Account> &linuxbrew)
{
    if (!linuxbrew) {
        fail(notInstalledError());
        return;
    }
    const QString error = checkHome(m_paths, *linuxbrew);
    if (!error.isEmpty()) {
        fail(error);
        return;
    }
    mountHome([this] {
        // Root only looks at what's inside: it's linuxbrew's.
        if (!QFileInfo::exists(m_paths.brew())) {
            fail(notInstalledError());
            return;
        }
        updateCatalog();
    });
}

void UpdateJob::updateCatalog()
{
    const QString runningText = i18n("Updating Homebrew's catalog (brew update)...");
    Q_EMIT stepStarted(runningText);
    runSandboxed(m_paths.brew(), {u"update"_s}, {}, [this, runningText](bool succeeded) {
        Q_EMIT stepFinished(succeeded ? i18n("Homebrew's catalog updated") : runningText, succeeded);
        if (succeeded) {
            succeed();
        } else {
            fail(i18n("Homebrew's catalog couldn't be updated."));
        }
    });
}

}
