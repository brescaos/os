// zum, BrescaOS's software manager (README.md).
#include "commands/info.h"
#include "commands/install.h"
#include "commands/search.h"
#include "commands/source/source.h"
#include "commands/uninstall.h"
#include "commands/update.h"
#include "core/commandline.h"

#include <KLocalizedString>

#include <QCommandLineParser>
#include <QCoreApplication>

using namespace Qt::StringLiterals;

int main(int argc, char *argv[])
{
    // Core only: zum will run as root, so it loads no GUI, plugins or themes.
    QCoreApplication app(argc, argv);
    KLocalizedString::setApplicationDomain(TRANSLATION_DOMAIN);
    QCoreApplication::setApplicationName(u"zum"_s);
    QCoreApplication::setApplicationVersion(QStringLiteral(ZUM_VERSION));

    QCommandLineParser parser;
    parser.setApplicationDescription(i18n("BrescaOS's software manager."));
    parser.addPositionalArgument(u"info"_s, i18n("Shows what a package is: zum info --help."));
    parser.addPositionalArgument(u"install"_s, i18n("Installs a package: zum install --help."));
    parser.addPositionalArgument(u"search"_s, i18n("Searches the sources' catalogs: zum search --help."));
    parser.addPositionalArgument(u"source"_s, i18n("Manages the sources of software: zum source --help."));
    parser.addPositionalArgument(u"uninstall"_s, i18n("Removes an installed package: zum uninstall --help."));
    parser.addPositionalArgument(u"update"_s, i18n("Updates the sources' catalogs: zum update --help."));
    const QCommandLineOption versionOption = parser.addVersionOption();
    // What follows the command is the command's, its options too.
    parser.setOptionsAfterPositionalArgumentsMode(QCommandLineParser::ParseAsPositionalArguments);
    parseArguments(parser, QCoreApplication::arguments(), i18n("Usage: zum [options] <command>"));
    if (parser.isSet(versionOption)) {
        parser.showVersion();
    }

    const QStringList positionalArguments = parser.positionalArguments();
    if (positionalArguments.isEmpty()) {
        exitWithError(i18n("missing command: run '%1 --help' to see them.", u"zum"_s));
    }
    const QString &command = positionalArguments.first();
    if (command == u"info"_s) {
        return runInfo(positionalArguments);
    }
    if (command == u"install"_s) {
        return runInstall(positionalArguments);
    }
    if (command == u"search"_s) {
        return runSearch(positionalArguments);
    }
    if (command == u"source"_s) {
        return runSource(positionalArguments);
    }
    if (command == u"uninstall"_s) {
        return runUninstall(positionalArguments);
    }
    if (command == u"update"_s) {
        return runUpdate(positionalArguments);
    }
    exitWithError(i18n("unknown command: %1. Commands: %2", command, u"info, install, search, source, uninstall, update"_s));
}
