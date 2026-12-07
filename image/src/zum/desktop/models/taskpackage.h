// A task's package as its page or row shows it (TaskQueue::enqueue()): in
// QML, a JavaScript object with these properties, by their names, so none
// can take another's place.
#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

struct TaskPackage {
    Q_GADGET
    QML_VALUE_TYPE(taskPackage)
    QML_STRUCTURED_VALUE
    Q_PROPERTY(QString source MEMBER source)
    Q_PROPERTY(QString packageId MEMBER packageId)
    Q_PROPERTY(QString name MEMBER name)
    Q_PROPERTY(QString version MEMBER version)
    Q_PROPERTY(QString description MEMBER description)
    Q_PROPERTY(QString iconSource MEMBER iconSource)

public:
    // brew or flatpak.
    QString source;
    QString packageId;
    QString name;
    // The one to install, or the one installed, to uninstall; empty if its
    // source didn't say.
    QString version;
    // Its one-line description, and its icon (PackageIcon.qml's iconSource).
    QString description;
    QString iconSource;
};
