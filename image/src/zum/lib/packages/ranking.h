// How packages rank against what's searched for, and which are called a
// name, whatever their source.
#pragma once

#include "package.h"

#include <QList>
#include <QString>

// packages, the best for term first: its name or id is term, then starts
// with it, then contains it, then the rest (what the source found in the
// description), without case; within each, the shorter name first, then by
// name, then as they came.
QList<Package> rankPackages(const QString &term, QList<Package> packages);

// Of packages, those called term, without case: their id, name or short id
// is term.
QList<Package> packagesCalled(const QString &term, const QList<Package> &packages);
