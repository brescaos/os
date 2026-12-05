// The installs asked for in the app, one at a time, first asked first: each
// is zum install --format=json as root through pkexec (polkit asks an
// administrator for their own password, kept 5 minutes, and refuses anyone
// else: polkit/zum.rules),
// its progress and result read from its JSON Lines
// (cli/output/installjson.h). Its rows, the one installing first, then
// those waiting, are for a list of them (the Installed page, later).
#pragma once

#include <QAbstractListModel>
#include <QPointer>
#include <QProcess>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

class InstallQueue : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Role {
        SourceRole = Qt::UserRole + 1,
        PackageIdRole,
        NameRole,
        // Whether it's installing; else it's waiting.
        IsInstallingRole,
        // 0 to 100; -1 while it's unknown: waiting, or installing before zum
        // says one (Homebrew never does).
        PercentRole,
    };

    // Installs with pkexec /usr/bin/zum.
    explicit InstallQueue(QObject *parent = nullptr);
    // Installs with zumCommand, a program and its first arguments (a test's
    // fake pkexec), followed by install --yes --format=json --<source> -- <id>.
    explicit InstallQueue(const QStringList &zumCommand, QObject *parent = nullptr);
    // Leaves the zum installing running, to its end.
    ~InstallQueue() override;

    // Adds the package last, unless it's already here; it starts at once if
    // nothing is installing.
    Q_INVOKABLE void enqueue(const QString &source, const QString &packageId, const QString &name);
    // Removes those waiting; the one installing goes on (quitting, Main.qml).
    Q_INVOKABLE void clearWaiting();
    // Whether the package is waiting or installing.
    bool contains(const QString &source, const QString &packageId) const;
    // The package's PercentRole; -1 also if it isn't here.
    int percent(const QString &source, const QString &packageId) const;

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

Q_SIGNALS:
    void countChanged();
    // The package was added, started installing, its percent changed or it
    // left the queue.
    void packageChanged(const QString &source, const QString &packageId);
    // It's installed (or already was), and leaves the queue.
    void installed(const QString &source, const QString &packageId);
    // A package couldn't be installed: errorText, a sentence to show, says
    // which and, if zum said, why. Not when polkit's password dialog was
    // dismissed: the package just leaves the queue.
    void failed(const QString &errorText);

private:
    struct Entry {
        QString source;
        QString packageId;
        QString name;
        bool isInstalling = false;
        int percent = -1;
    };

    // The row of the package; -1 if it isn't here.
    int rowOf(const QString &source, const QString &packageId) const;
    // Runs the first entry's install, if there's one and nothing installs.
    void startNext();
    // Handles the lines zum has printed so far.
    void readResultLines();
    // The first entry leaves the queue, with what its zum said, and the next starts.
    void finishInstall(int exitCode, QProcess::ExitStatus exitStatus);
    // Why the first entry failed, a sentence; empty if it was dismissed.
    QString failureText(int exitCode, QProcess::ExitStatus exitStatus) const;

    QStringList m_zumCommand;
    QList<Entry> m_entries;
    // The first entry's zum, while it runs.
    QPointer<QProcess> m_zum;
    // What it said last: whether it printed its result, and its error.
    bool m_hasResult = false;
    QString m_resultError;
    // FailedToStart: no finished() follows.
    bool m_hasFailedToStart = false;
};
