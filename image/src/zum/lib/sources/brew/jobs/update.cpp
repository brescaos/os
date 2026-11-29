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
        if (succeeded) {
            loadCatalog();
        } else {
            Q_EMIT stepFinished(runningText, false);
            fail(i18n("Homebrew's catalog couldn't be updated."));
        }
    });
}

void UpdateJob::loadCatalog()
{
    // brew update downloads the catalog, but the first brew that loads it
    // writes what it derives from it into the cache (its executables): a
    // user's can't, so that search would fail. git is always there: a search
    // that finds nothing fails. Without updating again.
    runSandboxed(m_paths.brew(), {u"search"_s, u"--formula"_s, u"git"_s}, {u"HOMEBREW_NO_AUTO_UPDATE=1"_s}, [this](bool succeeded) {
        Q_EMIT stepFinished(succeeded ? i18n("Homebrew's catalog updated")
                                      : i18n("Updating Homebrew's catalog (brew update)..."),
                            succeeded);
        if (succeeded) {
            succeed();
        } else {
            fail(i18n("Homebrew's catalog couldn't be updated."));
        }
    });
}

}
