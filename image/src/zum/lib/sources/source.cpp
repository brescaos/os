#include "source.h"

#include "../core/settings.h"

bool Source::isEnabled() const
{
    return Settings::isSourceEnabled(id());
}

bool Source::isUsed() const
{
    return isInstalled() && isEnabled();
}
