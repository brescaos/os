#include "arguments.h"

#include "error.h"
#include "../../lib/sources/sources.h"

#include <KLocalizedString>

#include <QCommandLineParser>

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
        throw ZumError{parser.errorText()};
    }
    if (parser.isSet(helpOption)) {
        exitWithHelp(parser, usage);
    }
}

QString takeOnlyArgument(const QCommandLineParser &parser, const QString &missingError)
{
    const QStringList positionalArguments = parser.positionalArguments();
    if (positionalArguments.isEmpty() || positionalArguments.first().trimmed().isEmpty()) {
        throw ZumError{missingError};
    }
    if (positionalArguments.size() > 1) {
        throw ZumError{i18n("unexpected argument: %1", positionalArguments.at(1))};
    }
    return positionalArguments.first();
}

void addSourceOptions(QCommandLineParser &parser)
{
    parser.addOptions({
        QCommandLineOption(u"brew"_s, i18n("Only Homebrew's formulae.")),
        QCommandLineOption(u"flatpak"_s, i18n("Only Flatpak's apps.")),
    });
}

QList<const Source *> sourcesAskedIn(const QCommandLineParser &parser)
{
    QList<const Source *> asked;
    for (const Source *source : Sources::all()) {
        if (parser.isSet(source->id())) {
            asked << source;
        }
    }
    return asked;
}

void addFormatOption(QCommandLineParser &parser)
{
    parser.addOption(QCommandLineOption(u"format"_s, i18n("Output format: text or json."), u"format"_s, u"text"_s));
}

QString formatAskedIn(const QCommandLineParser &parser)
{
    const QString format = parser.value(u"format"_s);
    if (format != u"json"_s && format != u"text"_s) {
        throw ZumError{i18n("unknown format: %1. Formats: json, text", format)};
    }
    return format;
}

void addSubcommands(QCommandLineParser &parser, const QList<Subcommand> &subcommands)
{
    for (const Subcommand &subcommand : subcommands) {
        parser.addPositionalArgument(subcommand.name, subcommand.summary);
    }
    parser.setOptionsAfterPositionalArgumentsMode(QCommandLineParser::ParseAsPositionalArguments);
}

int runSubcommand(const QCommandLineParser &parser, const QString &command, const QList<Subcommand> &subcommands)
{
    const QStringList positionalArguments = parser.positionalArguments();
    if (positionalArguments.isEmpty()) {
        throw ZumError{i18n("missing command: run '%1 --help' to see them.", command)};
    }
    QStringList names;
    for (const Subcommand &subcommand : subcommands) {
        if (subcommand.name == positionalArguments.first()) {
            return subcommand.run(positionalArguments);
        }
        names << subcommand.name;
    }
    throw ZumError{i18n("unknown command: %1. Commands: %2", positionalArguments.first(), names.join(u", "_s))};
}
