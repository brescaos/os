#include "sourceinfo.h"

#include "../../lib/sources/sources.h"

QString SourceInfo::name(const QString &source) const
{
    const Source *found = Sources::find(source);
    return found ? found->name() : QString();
}

bool SourceInfo::isTerminalTool(const QString &source) const
{
    const Source *found = Sources::find(source);
    return found && found->kind() == Source::Kind::TerminalTool;
}
