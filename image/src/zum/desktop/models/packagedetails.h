// What a package's page (qml/PackagePage.qml) shows of it: its source, id,
// name and description, as the card that opens it has them, and, once its
// source's InfoJob (infojob.h) has run in the background, the rest.
// Whether it's waiting or installing in the app's InstallQueue, and its
// percent.
#pragma once

#include "../../lib/jobs/infojob.h"
#include "installqueue.h"

#include <QObject>
#include <QPointer>
#include <QQmlParserStatus>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

class PackageDetails : public QObject, public QQmlParserStatus
{
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
    QML_ELEMENT
    // Set where it's declared, before its job starts.
    // brew or flatpak.
    Q_PROPERTY(QString source MEMBER m_source NOTIFY packageChanged)
    Q_PROPERTY(QString packageId MEMBER m_packageId NOTIFY packageChanged)
    Q_PROPERTY(QString name MEMBER m_name NOTIFY packageChanged)
    // Replaced by the source's, if it says one.
    Q_PROPERTY(QString description MEMBER m_description NOTIFY packageChanged)

    Q_PROPERTY(bool isLoading READ isLoading NOTIFY isLoadingChanged)
    // Why the job failed; empty if it didn't.
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)

    // What the job found (PackageInfo); empty, or false, until then.
    Q_PROPERTY(QString version READ version NOTIFY infoChanged)
    Q_PROPERTY(bool isInstalled READ isInstalled NOTIFY infoChanged)
    Q_PROPERTY(QString installedVersion READ installedVersion NOTIFY infoChanged)
    // False also if the source doesn't say.
    Q_PROPERTY(bool isUpdateAvailable READ isUpdateAvailable NOTIFY infoChanged)
    Q_PROPERTY(QString license READ license NOTIFY infoChanged)
    Q_PROPERTY(QString downloadSize READ downloadSize NOTIFY infoChanged)
    // Only an http or https one: it comes from the network, and opens in
    // the browser.
    Q_PROPERTY(QUrl homepage READ homepage NOTIFY infoChanged)
    Q_PROPERTY(QStringList dependencies READ dependencies NOTIFY infoChanged)
    Q_PROPERTY(QString fullDescription READ fullDescription NOTIFY infoChanged)
    // Only Flathub's (https://dl.flathub.org): opening the page downloads
    // them, which tells their server which app is looked at.
    Q_PROPERTY(QList<QUrl> screenshots READ screenshots NOTIFY infoChanged)

    // The queue that installs it: the app's (InstallQueue), set where it's
    // declared.
    Q_PROPERTY(InstallQueue *installQueue READ installQueue WRITE setInstallQueue NOTIFY installQueueChanged)
    // Whether it's waiting in installQueue or installing.
    Q_PROPERTY(bool isQueued READ isQueued NOTIFY installStateChanged)
    // Its install's percent, 0 to 100; -1 while it's unknown (InstallQueue's
    // PercentRole).
    Q_PROPERTY(int installPercent READ installPercent NOTIFY installStateChanged)

public:
    using QObject::QObject;
    // Cancels the job if it's still running (its page closed).
    ~PackageDetails() override;

    bool isLoading() const;
    QString errorText() const;
    QString version() const;
    bool isInstalled() const;
    QString installedVersion() const;
    bool isUpdateAvailable() const;
    QString license() const;
    QString downloadSize() const;
    QUrl homepage() const;
    QStringList dependencies() const;
    QString fullDescription() const;
    QList<QUrl> screenshots() const;
    InstallQueue *installQueue() const;
    void setInstallQueue(InstallQueue *installQueue);
    bool isQueued() const;
    int installPercent() const;

    // Runs job, which deletes itself, and shows what it finds:
    // componentComplete() does it with the source's on the system.
    void load(InfoJob *job);

    void classBegin() override;
    void componentComplete() override;

Q_SIGNALS:
    void packageChanged();
    void isLoadingChanged();
    void errorTextChanged();
    void infoChanged();
    void installQueueChanged();
    void installStateChanged();

private:
    QString m_source;
    QString m_packageId;
    QString m_name;
    QString m_description;
    QPointer<InfoJob> m_job;
    QString m_errorText;
    PackageInfo m_info;
    QPointer<InstallQueue> m_installQueue;
};
