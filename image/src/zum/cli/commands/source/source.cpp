#include "source.h"

#include "disable.h"
#include "enable.h"
#include "install.h"
#include "uninstall.h"
#include "../../core/arguments.h"
#include "../../core/error.h"
#include "../../core/privileges.h"
#include "../../core/sources.h"
#include "../../../lib/core/settings.h"
#include "../../../lib/sources/sources.h"

#include <KLocalizedString>

#include <QCommandLineParser>

#include <cstdio>

using namespace Qt::StringLiterals;

int runSource(const QStringList &arguments)
{
    const QList<Subcommand> subcommands{
        {u"install"_s, i18n("Installs a source: zum source install --help."), runSourceInstall},
        {u"uninstall"_s, i18n("Removes a source: zum source uninstall --help."), runSourceUninstall},
        {u"enable"_s, i18n("Enables a source: zum source enable --help."), runSourceEnable},
        {u"disable"_s, i18n("Disables a source: zum source disable --help."), runSourceDisable},
    };
    QCommandLineParser parser;
    parser.setApplicationDescription(i18n("Manages the sources of software."));
    addSubcommands(parser, subcommands);
    parseArguments(parser, arguments, i18n("Usage: zum source [options] <command>"));
    return runSubcommand(parser, u"zum source"_s, subcommands);
}

QString checkSource(const QStringList &positionalArguments, const QStringList &sources)
{
    if (positionalArguments.isEmpty()) {
        throw ZumError{i18n("missing source. Sources: %1", sources.join(u", "_s))};
    }
    if (positionalArguments.size() > 1) {
        throw ZumError{i18n("unexpected argument: %1", positionalArguments.at(1))};
    }
    const QString &source = positionalArguments.first();
    if (!sources.contains(source)) {
        throw ZumError{i18n("unknown source: %1. Sources: %2", source, sources.join(u", "_s))};
    }
    return source;
}

int switchSource(const QStringList &arguments, SourceSwitch sourceSwitch, const QString &description, const QString &usage)
{
    QCommandLineParser parser;
    parser.setApplicationDescription(description);
    parser.addPositionalArgument(u"source"_s, i18n("The source: brew (Homebrew) or flatpak (Flatpak)."));
    parseArguments(parser, arguments, usage);
    QStringList ids;
    for (const Source *source : Sources::all()) {
        ids << source->id();
    }
    const Source *source = Sources::find(checkSource(parser.positionalArguments(), ids));
    const bool isEnabled = sourceSwitch == SourceSwitch::Enable;
    const QString sudoCommand = u"sudo zum source %1 %2"_s.arg(isEnabled ? u"enable"_s : u"disable"_s, source->id());
    requireRoot(i18n("run it with sudo: %1", sudoCommand));
    // Installing it enables it, and removing it disables it.
    if (!source->isInstalled()) {
        throw ZumError{notInstalledError(*source)};
    }
    if (!Settings::setSourceEnabled(source->id(), isEnabled)) {
        throw ZumError{i18n("%1 couldn't be written.", Settings::systemPath)};
    }
    std::puts(qPrintable(isEnabled ? i18n("%1 enabled.", source->name()) : i18n("%1 disabled.", source->name())));
    return 0;
}
