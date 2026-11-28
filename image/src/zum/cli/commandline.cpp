#include "commandline.h"

#include <KLocalizedString>

#include <QCommandLineParser>
#include <QStringList>

#include <cstdio>
#include <cstdlib>

using namespace Qt::StringLiterals;

namespace
{

// QCommandLineParser's help starts with "Usage: <argv[0]> [options]", the
// same at every level: this one has the level's usage instead.
[[noreturn]] void exitWithHelp(const QCommandLineParser &parser, const QString &usage)
{
    const QString help = parser.helpText();
    std::fputs(qPrintable(usage + help.mid(help.indexOf(u'\n'))), stdout);
    std::exit(EXIT_SUCCESS);
}

}

void parseArguments(QCommandLineParser &parser, const QStringList &arguments, const QString &usage)
{
    // Not addHelpOption(): it also adds --help-all, which lists Qt's own
    // options, such as a debugger's, that zum doesn't take.
    const QCommandLineOption helpOption({u"h"_s, u"help"_s}, i18n("Displays this help."));
    parser.addOption(helpOption);
    if (!parser.parse(arguments)) {
        exitWithError(parser.errorText());
    }
    if (parser.isSet(helpOption)) {
        exitWithHelp(parser, usage);
    }
}

void exitWithError(const QString &message)
{
    std::fprintf(stderr, "zum: %s\n", qPrintable(message));
    std::exit(EXIT_FAILURE);
}
