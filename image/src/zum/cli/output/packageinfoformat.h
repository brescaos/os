// How zum shows what a package is (zum info, zum install).
#pragma once

#include "../../lib/packages/package.h"

#include <QString>

// info, the same fields for every source, the values aligned and cleaned
// (Terminal::cleanLine: they come from the network), one its source doesn't
// say "unknown". On a terminal, the labels in gray and the name in bold;
// elsewhere "Label: value" each.
QString formatInfo(const PackageInfo &info, bool isTerminal);
