#include "enable.h"

#include "source.h"

#include <KLocalizedString>

int runSourceEnable(const QStringList &arguments)
{
    return switchSource(arguments, SourceSwitch::Enable,
                        i18n("Enables a source of software: zum searches it, shows and installs what it has, and updates its "
                             "catalog."),
                        i18n("Usage: zum source enable [options] <source>"));
}
