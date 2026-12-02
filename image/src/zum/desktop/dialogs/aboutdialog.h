// Help > About Zum: KDE's About dialog, as Dolphin's, for the app's KAboutData
// (main.cpp), with only its About tab.
#pragma once

#include <QObject>
#include <QPointer>
#include <QWindow>
#include <QtQml/qqmlregistration.h>

class KAboutApplicationDialog;

class AboutDialog : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    using QObject::QObject;

    // Shows the dialog over transientParent, or brings it forward if it's open.
    Q_INVOKABLE void open(QWindow *transientParent);

private:
    QPointer<KAboutApplicationDialog> m_dialog;
};
