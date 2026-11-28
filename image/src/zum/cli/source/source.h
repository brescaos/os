// zum source: the sources of software (today only Homebrew, brew), and what
// its commands share.
#pragma once

#include <QStringList>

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

// Runs job, one line per step (what the commands print isn't shown yet),
// and returns 0, or exits with its error.
int runJob(Brew::Job &job);
