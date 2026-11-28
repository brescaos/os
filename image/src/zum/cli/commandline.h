// What every level of zum's command line shares (zum, zum source, zum source
// install): its own --help and its errors.
#pragma once

#include <QStringList>

class QCommandLineParser;

// Adds -h/--help to parser and parses arguments (their first one is skipped,
// as a program's name): exits with the error if they don't parse, or with the
// help, usage its first line, if they ask for it.
void parseArguments(QCommandLineParser &parser, const QStringList &arguments, const QString &usage);

// Prints "zum: <message>" on stderr and exits with 1.
[[noreturn]] void exitWithError(const QString &message);
