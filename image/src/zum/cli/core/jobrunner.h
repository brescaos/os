// Running zum's jobs (lib/core/job.h) on the command line: at once, shown by
// a Progress, cancelled by Ctrl+C.
#pragma once

#include <QList>

class Job;
class Progress;

// Runs jobs at once, shown by progress (which follows them), until every one
// has finished; Ctrl+C (SIGINT) or SIGTERM cancels them.
void waitForJobs(const QList<Job *> &jobs);

// If one of jobs failed, shows the last lines its commands printed and its
// error, for each that failed, and the log, then throws ZumError, already
// shown, its message their errors, one a line.
void throwIfAnyFailed(const QList<Job *> &jobs, const Progress &progress);

// waitForJobs, then throwIfAnyFailed.
void runJobs(const QList<Job *> &jobs, const Progress &progress);
