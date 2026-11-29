#include "sources.h"

#include "commandline.h"
#include "../lib/core/settings.h"
#include "../lib/sources/brew/paths.h"

#include <KLocalizedString>

#include <QFileInfo>

using namespace Qt::StringLiterals;

UsedSources usedSourcesOrExit(bool isBrewAsked, bool isFlatpakAsked)
{
    if (isBrewAsked && !isBrewInstalled()) {
        exitWithError(i18n("Homebrew isn't installed. An administrator can install it with: sudo zum source install brew"));
    }
    const bool isBrewEnabled = Settings::isSourceEnabled(u"brew"_s);
    const bool isFlatpakEnabled = Settings::isSourceEnabled(u"flatpak"_s);
    if (isBrewAsked && !isBrewEnabled) {
        exitWithError(disabledError(u"brew"_s));
    }
    if (isFlatpakAsked && !isFlatpakEnabled) {
        exitWithError(disabledError(u"flatpak"_s));
    }
    const bool isEverySource = !isBrewAsked && !isFlatpakAsked;
    return {
        .isBrewUsed = isBrewAsked || (isEverySource && isBrewEnabled && isBrewInstalled()),
        .isFlatpakUsed = isFlatpakAsked || (isEverySource && isFlatpakEnabled),
    };
}

bool isBrewInstalled()
{
    return QFileInfo::exists(Brew::Paths().brew());
}

QString sourceName(const QString &source)
{
    return source == u"brew"_s ? u"Homebrew"_s : u"Flatpak"_s;
}

QString disabledError(const QString &source)
{
    return i18n("%1 is disabled. An administrator can enable it with: sudo zum source enable %2", sourceName(source), source);
}

QString noSourceEnabledError()
{
    return i18n("every source is disabled. An administrator can enable one with: sudo zum source enable <source>");
}
