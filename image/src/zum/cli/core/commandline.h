// What every level of zum's command line shares (zum, zum source, zum source
// install): its own --help, its errors and running its jobs.
#pragma once

#include <QStringList>

class Job;
class Progress;
class QCommandLineParser;

// Adds -h/--help to parser and parses arguments (their first one is skipped,
// as a program's name): exits with the error if they don't parse, or with the
// help, usage its first line, if they ask for it.
void parseArguments(QCommandLineParser &parser, const QStringList &arguments, const QString &usage);

// Prints "zum: <message>" on stderr and exits with 1.
[[noreturn]] void exitWithError(const QString &message);

// Takes lockPath, held until zum exits, so that one zum at a time changes or
// updates the sources: exits with an error if another one holds it.
void lockOrExit(const QString &lockPath = QStringLiteral("/run/zum.lock"));

// Runs jobs at once, shown by progress (which follows them), until every one
// has finished; Ctrl+C (SIGINT) or SIGTERM cancels them.
void waitForJobs(const QList<Job *> &jobs);

// If one of jobs failed, exits with 1, after the last lines its commands
// printed and its error, for each that failed, and the log.
void exitIfAnyFailed(const QList<Job *> &jobs, const Progress &progress);

// waitForJobs, then exitIfAnyFailed.
void runJobs(const QList<Job *> &jobs, Progress &progress);

// Runs zum again as root, with arguments (install --yes …), through sudo,
// which asks for the user's password; exits with an error if sudo can't run.
[[noreturn]] void runWithSudo(const QStringList &arguments);
