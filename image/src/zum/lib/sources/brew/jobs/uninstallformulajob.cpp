#include "uninstallformulajob.h"

#include <KLocalizedString>

#include <QTimer>

using namespace Qt::StringLiterals;

namespace Brew
{

UninstallFormulaJob::UninstallFormulaJob(const SearchResult &formula, const Paths &paths, QObject *parent)
    : Job(paths, u"zum-brew-uninstall-formula"_s, parent)
    , m_formula(formula)
{
}

void UninstallFormulaJob::start()
{
    QTimer::singleShot(0, this, [this] {
        prepareHomebrew([this] {
            removeFormula();
        });
    });
}

void UninstallFormulaJob::removeFormula()
{
    const QString runningText = i18n("Removing %1 with Homebrew...", m_formula.id);
    Q_EMIT stepStarted(runningText);
    // brew refuses if another formula needs it, saying which.
    runSandboxed(m_paths.brew(), {u"uninstall"_s, m_formula.id}, {}, [this, runningText](bool succeeded) {
        Q_EMIT stepFinished(succeeded ? i18n("%1 removed", m_formula.id) : runningText, succeeded);
        if (succeeded) {
            removeUnneededFormulae();
        } else {
            fail(i18n("%1 couldn't be removed.", m_formula.id));
        }
    });
}

void UninstallFormulaJob::removeUnneededFormulae()
{
    const QString runningText = i18n("Removing the formulae nothing needs (brew autoremove)...");
    Q_EMIT stepStarted(runningText);
    runSandboxed(m_paths.brew(), {u"autoremove"_s}, {}, [this, runningText](bool succeeded) {
        Q_EMIT stepFinished(succeeded ? i18n("Formulae nothing needs removed") : runningText, succeeded);
        if (succeeded) {
            succeed();
        } else {
            fail(i18n("the formulae nothing needs couldn't be removed."));
        }
    });
}

}
