#include "updatejob.h"

#include <KLocalizedString>

#include <QTimer>

using namespace Qt::StringLiterals;

namespace Brew
{

UpdateJob::UpdateJob(const Paths &paths, QObject *parent)
    : Job(paths, u"zum-brew-update"_s, parent)
{
}

void UpdateJob::start()
{
    QTimer::singleShot(0, this, [this] {
        prepareHomebrew([this] {
            updateCatalog();
        });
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
