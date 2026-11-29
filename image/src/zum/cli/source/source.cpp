#include "source.h"

#include "../commandline.h"
#include "../sources.h"
#include "../../lib/core/settings.h"
#include "disable/disable.h"
#include "enable/enable.h"
#include "install/install.h"
#include "uninstall/uninstall.h"

#include <KLocalizedString>

#include <QCommandLineParser>

#include <cstdio>
#include <unistd.h>

using namespace Qt::StringLiterals;

int runSource(const QStringList &arguments)
{
    QCommandLineParser parser;
    parser.setApplicationDescription(i18n("Manages the sources of software."));
    parser.addPositionalArgument(u"install"_s, i18n("Installs a source: zum source install --help."));
    parser.addPositionalArgument(u"uninstall"_s, i18n("Removes a source: zum source uninstall --help."));
    parser.addPositionalArgument(u"enable"_s, i18n("Enables a source: zum source enable --help."));
    parser.addPositionalArgument(u"disable"_s, i18n("Disables a source: zum source disable --help."));
    // What follows the command is the command's, its options too.
    parser.setOptionsAfterPositionalArgumentsMode(QCommandLineParser::ParseAsPositionalArguments);
    parseArguments(parser, arguments, i18n("Usage: zum source [options] <command>"));

    const QStringList positionalArguments = parser.positionalArguments();
    if (positionalArguments.isEmpty()) {
        exitWithError(i18n("missing command: run '%1 --help' to see them.", u"zum source"_s));
    }
    const QString &command = positionalArguments.first();
    if (command == u"install"_s) {
        return runSourceInstall(positionalArguments);
    }
    if (command == u"uninstall"_s) {
        return runSourceUninstall(positionalArguments);
    }
    if (command == u"enable"_s) {
        return runSourceEnable(positionalArguments);
    }
    if (command == u"disable"_s) {
        return runSourceDisable(positionalArguments);
    }
    exitWithError(i18n("unknown command: %1. Commands: %2", command, u"install, uninstall, enable, disable"_s));
}

QString checkSource(const QStringList &positionalArguments, const QStringList &sources)
{
    if (positionalArguments.isEmpty()) {
        exitWithError(i18n("missing source. Sources: %1", sources.join(u", "_s)));
    }
    if (positionalArguments.size() > 1) {
        exitWithError(i18n("unexpected argument: %1", positionalArguments.at(1)));
    }
    const QString &source = positionalArguments.first();
    if (!sources.contains(source)) {
        exitWithError(i18n("unknown source: %1. Sources: %2", source, sources.join(u", "_s)));
    }
    return source;
}

int switchSource(const QStringList &arguments, bool isEnabled, const QString &description, const QString &usage)
{
    QCommandLineParser parser;
    parser.setApplicationDescription(description);
    parser.addPositionalArgument(u"source"_s, i18n("The source: brew (Homebrew) or flatpak (Flatpak)."));
    parseArguments(parser, arguments, usage);
    const QString source = checkSource(parser.positionalArguments(), {u"brew"_s, u"flatpak"_s});
    if (geteuid() != 0) {
        exitWithError(i18n("run it with sudo: %1", u"sudo zum source %1 %2"_s.arg(isEnabled ? u"enable"_s : u"disable"_s, source)));
    }
    // Installing it enables it, and removing it disables it.
    if (source == u"brew"_s && !isBrewInstalled()) {
        exitWithError(i18n("Homebrew isn't installed. An administrator can install it with: sudo zum source install brew"));
    }
    if (!Settings::setSourceEnabled(source, isEnabled)) {
        exitWithError(i18n("%1 couldn't be written.", Settings::systemPath));
    }
    std::puts(qPrintable(isEnabled ? i18n("%1 enabled.", sourceName(source)) : i18n("%1 disabled.", sourceName(source))));
    return 0;
}
