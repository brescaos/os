// zum source: the sources of software (today only Homebrew, brew), and what
// its commands share.
#pragma once

#include <QStringList>

class Progress;

namespace Brew
{
class Job;
}

// Runs zum source with arguments, what follows "source" (their first one is
// skipped, as a program's name), and returns its exit status.
int runSource(const QStringList &arguments);

// Exits with an error unless a command's positional arguments are one
// source zum knows: brew.
void checkSource(const QStringList &positionalArguments);

// Runs job, shown by progress; Ctrl+C (SIGINT) or SIGTERM cancels it. If it
// fails, exits with its error, after the last lines its commands printed
// and its log.
void runJob(Brew::Job &job, Progress &progress);
