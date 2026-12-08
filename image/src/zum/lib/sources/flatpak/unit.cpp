#include "unit.h"

using namespace Qt::StringLiterals;

namespace Flatpak
{

QStringList unitArguments(const Paths &paths, const QString &unit, const QStringList &arguments)
{
    return QStringList{
               u"--unit="_s + unit,
               u"--pipe"_s,
               u"--wait"_s,
               u"--collect"_s,
               u"--quiet"_s,
               u"--property=WorkingDirectory=/"_s,
               u"--setenv=PATH=/usr/bin:/usr/sbin"_s,
               u"--setenv=LANG=C.UTF-8"_s,
               u"--"_s,
               paths.flatpak,
           }
        + arguments;
}

}
