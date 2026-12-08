// Every source zum knows (source.h), one instance each, for as long as zum
// runs.
#pragma once

#include "source.h"

#include <QList>
#include <QString>

namespace Sources
{

// In the order zum shows them: Homebrew, Flatpak.
const QList<const Source *> &all();

// The one whose id is id, or nullptr.
const Source *find(const QString &id);

// Those installed and enabled (Source::isUsed()).
QList<const Source *> used();

}
