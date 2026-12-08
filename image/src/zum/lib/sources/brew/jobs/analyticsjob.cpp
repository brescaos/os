#include "analyticsjob.h"

#include <KLocalizedString>

#include <QTimer>

using namespace Qt::StringLiterals;

namespace Brew
{

AnalyticsJob::AnalyticsJob(bool isOn, const Paths &paths, QObject *parent)
    : Job(paths, u"zum-brew-analytics"_s, parent)
    , m_isOn(isOn)
{
}

void AnalyticsJob::start()
{
    QTimer::singleShot(0, this, [this] {
        runSandboxed(m_paths.brew(), {u"analytics"_s, m_isOn ? u"on"_s : u"off"_s}, {}, [this](bool succeeded) {
            if (succeeded) {
                succeed();
            } else {
                fail(m_isOn ? i18n("Homebrew's analytics couldn't be turned on.") : i18n("Homebrew's analytics couldn't be turned off."));
            }
        });
    });
}

}
