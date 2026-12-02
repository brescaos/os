// zum, BrescaOS's software manager (README.md).
#include "commands/info.h"
#include "commands/install.h"
#include "commands/search.h"
#include "commands/source/source.h"
#include "commands/uninstall.h"
#include "commands/update.h"
#include "core/arguments.h"
#include "core/error.h"

#include <KLocalizedString>

#include <QCommandLineParser>
#include <QCoreApplication>

#include <cstdio>

using namespace Qt::StringLiterals;

int main(int argc, char *argv[])
{
    // Core only: zum will run as root, so it loads no GUI, plugins or themes.
    QCoreApplication app(argc, argv);
    KLocalizedString::setApplicationDomain(TRANSLATION_DOMAIN);
    QCoreApplication::setApplicationName(u"zum"_s);
    QCoreApplication::setApplicationVersion(QStringLiteral(ZUM_VERSION));

    const QList<Subcommand> subcommands{
        {u"info"_s, i18n("Shows what a package is: zum info --help."), runInfo},
        {u"install"_s, i18n("Installs a package: zum install --help."), runInstall},
        {u"search"_s, i18n("Searches the sources' catalogs: zum search --help."), runSearch},
        {u"source"_s, i18n("Manages the sources of software: zum source --help."), runSource},
        {u"uninstall"_s, i18n("Removes an installed package: zum uninstall --help."), runUninstall},
        {u"update"_s, i18n("Updates the sources' catalogs: zum update --help."), runUpdate},
    };
    try {
        QCommandLineParser parser;
        parser.setApplicationDescription(i18n("BrescaOS's software manager."));
        addSubcommands(parser, subcommands);
        const QCommandLineOption versionOption = parser.addVersionOption();
        parseArguments(parser, QCoreApplication::arguments(), i18n("Usage: zum [options] <command>"));
        if (parser.isSet(versionOption)) {
            parser.showVersion();
        }
        return runSubcommand(parser, u"zum"_s, subcommands);
    } catch (const ZumError &error) {
        if (!error.message.isEmpty()) {
            std::fprintf(stderr, "zum: %s\n", qPrintable(error.message));
        }
        return error.exitStatus;
    }
}
