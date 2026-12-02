// What flatpak search and flatpak list print of apps, with
// --columns=application,name,version,description, as zum's results.
#pragma once

#include "../../packages/package.h"

#include <QList>

namespace Flatpak
{

// Off a terminal, a line per app and branch, its columns separated by tabs:
// each app once. Anything else (finding nothing, search says so) is skipped.
QList<Package> parseApps(const QString &printed);

}
