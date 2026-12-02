// What QML knows of the sources (lib/sources/sources.h), by their id: so that
// it never compares one.
#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

class SourceInfo : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    using QObject::QObject;

    // source's name for people (Homebrew, Flatpak); empty if there's no such
    // source (a skeleton's).
    Q_INVOKABLE QString name(const QString &source) const;

    // Whether source installs terminal tools (Homebrew's), not apps.
    Q_INVOKABLE bool isTerminalTool(const QString &source) const;
};
