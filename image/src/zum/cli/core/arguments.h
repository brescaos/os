// What every level of zum's command line does with its arguments: its own
// --help, its subcommands (zum, zum source), its one argument, the sources
// asked for and the output's format.
#pragma once

#include <QList>
#include <QString>
#include <QStringList>

class QCommandLineParser;
class Source;

// Adds -h/--help to parser and parses arguments (their first one is skipped,
// as a program's name): throws ZumError if they don't parse, or exits with
// the help, usage its first line, if they ask for it.
void parseArguments(QCommandLineParser &parser, const QStringList &arguments, const QString &usage);

// The one positional argument parser has: throws ZumError with missingError
// if there's none (or only spaces), or if there's more than one.
QString takeOnlyArgument(const QCommandLineParser &parser, const QString &missingError);

// Adds --brew and --flatpak, a source's ids, which keep to what it has.
void addSourceOptions(QCommandLineParser &parser);

// The sources whose option (--brew, --flatpak: their ids) parser has.
QList<const Source *> sourcesAskedIn(const QCommandLineParser &parser);

// Adds --format, the output's: json or text, the default.
void addFormatOption(QCommandLineParser &parser);

// parser's --format (addFormatOption()): json or text; throws ZumError if
// it's another.
QString formatAskedIn(const QCommandLineParser &parser);

// A command of a level of zum's command line, which runs with what follows
// its name, and returns its exit status.
struct Subcommand {
    QString name;
    // Its line in the level's help.
    QString summary;
    int (*run)(const QStringList &arguments);
};

// Adds subcommands to parser's help, and leaves what follows one to it, its
// options too.
void addSubcommands(QCommandLineParser &parser, const QList<Subcommand> &subcommands);

// Runs the one of subcommands parser's positional arguments start with, with
// them, and returns its exit status; throws ZumError if there's none, or if
// it's unknown. command: the level, as its help names it (zum, zum source).
int runSubcommand(const QCommandLineParser &parser, const QString &command, const QList<Subcommand> &subcommands);
