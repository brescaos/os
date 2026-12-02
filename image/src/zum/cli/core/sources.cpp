#include "sources.h"

#include "error.h"
#include "../../lib/sources/sources.h"

#include <KLocalizedString>

QList<const Source *> usedSources(const QList<const Source *> &askedSources)
{
    for (const Source *source : askedSources) {
        if (!source->isInstalled()) {
            throw ZumError{notInstalledError(*source)};
        }
        if (!source->isEnabled()) {
            throw ZumError{disabledError(*source)};
        }
    }
    return askedSources.isEmpty() ? Sources::used() : askedSources;
}

QString notInstalledError(const Source &source)
{
    return i18n("%1 isn't installed. An administrator can install it with: sudo zum source install %2", source.name(),
                source.id());
}

QString disabledError(const Source &source)
{
    return i18n("%1 is disabled. An administrator can enable it with: sudo zum source enable %2", source.name(), source.id());
}

QString noSourceEnabledError()
{
    return i18n("every source is disabled. An administrator can enable one with: sudo zum source enable <source>");
}
