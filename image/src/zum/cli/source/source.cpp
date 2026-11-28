#include "source.h"

#include "../commandline.h"
#include "install/install.h"

#include <KLocalizedString>

#include <QCommandLineParser>

using namespace Qt::StringLiterals;

int runSource(const QStringList &arguments)
{
    QCommandLineParser parser;
    parser.setApplicationDescription(i18n("Manages the sources of software."));
    parser.addPositionalArgument(u"install"_s, i18n("Installs a source: zum source install --help."));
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
    exitWithError(i18n("unknown command: %1. Commands: %2", command, u"install"_s));
}
