#include "installformulajob.h"

#include <KLocalizedString>

#include <QTimer>

using namespace Qt::StringLiterals;

namespace Brew
{

InstallFormulaJob::InstallFormulaJob(const SearchResult &formula, const Paths &paths, QObject *parent)
    : Job(paths, u"zum-brew-install-formula"_s, parent)
    , m_formula(formula)
{
}

void InstallFormulaJob::start()
{
    QTimer::singleShot(0, this, [this] {
        prepareHomebrew([this] {
            installFormula();
        });
    });
}

void InstallFormulaJob::installFormula()
{
    const QString runningText = i18n("Installing %1 with Homebrew...", m_formula.id);
    Q_EMIT stepStarted(runningText);
    runSandboxed(m_paths.brew(), {u"install"_s, m_formula.id}, {}, [this, runningText](bool succeeded) {
        Q_EMIT stepFinished(succeeded ? i18n("%1 installed", m_formula.id) : runningText, succeeded);
        if (succeeded) {
            succeed();
        } else {
            fail(i18n("%1 couldn't be installed.", m_formula.id));
        }
    });
}

}
