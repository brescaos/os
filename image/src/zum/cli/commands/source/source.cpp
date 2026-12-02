#include "source.h"

#include "disable.h"
#include "enable.h"
#include "install.h"
#include "uninstall.h"
#include "../../core/commandline.h"
#include "../../core/sources.h"
#include "../../../lib/core/settings.h"
#include "../../../lib/sources/sources.h"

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
    QStringList ids;
    for (const Source *source : Sources::all()) {
        ids << source->id();
    }
    const Source *source = Sources::find(checkSource(parser.positionalArguments(), ids));
    if (geteuid() != 0) {
        exitWithError(
            i18n("run it with sudo: %1", u"sudo zum source %1 %2"_s.arg(isEnabled ? u"enable"_s : u"disable"_s, source->id())));
    }
    // Installing it enables it, and removing it disables it.
    if (!source->isInstalled()) {
        exitWithError(notInstalledError(*source));
    }
    if (!Settings::setSourceEnabled(source->id(), isEnabled)) {
        exitWithError(i18n("%1 couldn't be written.", Settings::systemPath));
    }
    std::puts(qPrintable(isEnabled ? i18n("%1 enabled.", source->name()) : i18n("%1 disabled.", source->name())));
    return 0;
}
