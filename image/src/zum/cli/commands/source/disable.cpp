#include "disable.h"

#include "source.h"

#include <KLocalizedString>

int runSourceDisable(const QStringList &arguments)
{
    return switchSource(arguments, SourceSwitch::Disable,
                        i18n("Disables a source of software: zum no longer searches it, shows or installs what it has, nor updates its "
                             "catalog, but still removes what's installed from it."),
                        i18n("Usage: zum source disable [options] <source>"));
}
