// The Installed page's model: its jobs run while the event loop does, then
// what they found is one list by name, whatever the source, filtered by text
// and kind; a source that fails says why, and the others' packages show;
// with the app's task queue (a fake pkexec), a package's uninstall shows on
// its row, and it leaves the list once uninstalled; a source is listed again
// once the queue installs from it, and only each source's last listing counts.
#include "../../../desktop/models/installedmodel.h"
#include "../../../lib/sources/source.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

#include <memory>

using namespace Qt::StringLiterals;

namespace
{

// Finishes on the event loop, after delay, with packages, or with errorText.
class FakeListInstalledJob : public ListInstalledJob
{
public:
    explicit FakeListInstalledJob(const QList<Package> &packages, int delay, const QString &errorText = {})
        : ListInstalledJob(nullptr)
        , m_packages(packages)
        , m_delay(delay)
        , m_errorText(errorText)
    {
    }

    void start() override
    {
        QTimer::singleShot(m_delay, this, [this] {
            if (m_errorText.isEmpty()) {
                succeed();
            } else {
                fail(m_errorText);
            }
        });
    }

    QList<Package> packages() const override
    {
        return m_packages;
    }

private:
    const QList<Package> m_packages;
    const int m_delay;
    const QString m_errorText;
};

// An InstalledModel whose new jobs, those an install asks for, find
// packagesFound; listedSourceIds says which sources they were for.
class FakeJobsInstalledModel : public InstalledModel
{
public:
    QList<Package> packagesFound;
    QStringList listedSourceIds;

protected:
    ListInstalledJob *createListInstalledJob(const Source &source) override
    {
        listedSourceIds << source.id();
        return new FakeListInstalledJob(packagesFound, 0);
    }
};

Package package(const QString &source, const QString &id, const QString &name)
{
    return {.source = source, .id = id, .name = name, .version = u"1.0"_s, .description = {}, .shortId = {}};
}

const QList<Package> flatpakApps{package(u"flatpak"_s, u"org.kde.kate"_s, u"Kate"_s),
                                      package(u"flatpak"_s, u"org.mozilla.firefox"_s, u"Firefox"_s)};
const QList<Package> brewFormulae{package(u"brew"_s, u"git"_s, u"git"_s), package(u"brew"_s, u"htop"_s, u"htop"_s)};

QStringList names(const InstalledModel &model)
{
    QStringList names;
    for (int row = 0; row < model.rowCount(); ++row) {
        names << model.index(row).data(InstalledModel::NameRole).toString();
    }
    return names;
}

}

class InstalledModelTest : public QObject
{
    Q_OBJECT

    std::unique_ptr<QTemporaryDir> m_fakes;

    QString fake(const QString &name) const
    {
        return m_fakes->filePath(name);
    }

private Q_SLOTS:
    void init()
    {
        qputenv("LANGUAGE", "en");
        // The fakes keep their state in their own folder: a copy of them.
        m_fakes = std::make_unique<QTemporaryDir>();
        QVERIFY(m_fakes->isValid());
        const QDir sources(QStringLiteral(FAKES_DIR));
        for (const QString &name : sources.entryList(QDir::Files)) {
            QVERIFY(QFile::copy(sources.filePath(name), fake(name)));
        }
    }

    void testShowsEverySourcesPackagesByName()
    {
        InstalledModel model;
        model.load(u"flatpak"_s, new FakeListInstalledJob(flatpakApps, 50));
        model.load(u"brew"_s, new FakeListInstalledJob(brewFormulae, 100));
        QVERIFY(model.isLoading());
        QCOMPARE(model.rowCount(), 0);

        QTRY_VERIFY(!model.isLoading());
        QCOMPARE(model.errorTexts(), QStringList());
        QCOMPARE(names(model), QStringList({u"Firefox"_s, u"git"_s, u"htop"_s, u"Kate"_s}));
        const QModelIndex kate = model.index(3);
        QCOMPARE(kate.data(InstalledModel::SourceRole).toString(), u"flatpak"_s);
        QCOMPARE(kate.data(InstalledModel::PackageIdRole).toString(), u"org.kde.kate"_s);
        QCOMPARE(kate.data(InstalledModel::VersionRole).toString(), u"1.0"_s);
        // A Flatpak app's icon is its id, in the theme; a formula has none.
        QCOMPARE(kate.data(InstalledModel::IconSourceRole).toString(), u"org.kde.kate"_s);
        QCOMPARE(model.index(1).data(InstalledModel::IconSourceRole).toString(), QString());
    }

    void testFiltersByTextAndKind()
    {
        InstalledModel model;
        model.load(u"flatpak"_s, new FakeListInstalledJob(flatpakApps, 0));
        model.load(u"brew"_s, new FakeListInstalledJob(brewFormulae, 0));
        QTRY_VERIFY(!model.isLoading());

        model.setKind(InstalledModel::Apps);
        QCOMPARE(names(model), QStringList({u"Firefox"_s, u"Kate"_s}));
        model.setKind(InstalledModel::Tools);
        QCOMPARE(names(model), QStringList({u"git"_s, u"htop"_s}));
        model.setKind(InstalledModel::AllKinds);
        // By name or id, without case.
        model.setFilterText(u"MOZILLA"_s);
        QCOMPARE(names(model), QStringList({u"Firefox"_s}));
        model.setFilterText(u"t"_s);
        QCOMPARE(names(model), QStringList({u"git"_s, u"htop"_s, u"Kate"_s}));
        model.setFilterText({});
        QCOMPARE(model.rowCount(), 4);
    }

    void testShowsAFailedSourcesErrorAndTheOthersPackages()
    {
        InstalledModel model;
        QSignalSpy errors(&model, &InstalledModel::errorTextsChanged);
        model.load(u"flatpak"_s, new FakeListInstalledJob(flatpakApps, 0));
        model.load(u"brew"_s, new FakeListInstalledJob({}, 0, u"Homebrew couldn't list what it has installed."_s));

        QVERIFY(errors.wait());
        QTRY_VERIFY(!model.isLoading());
        QCOMPARE(model.errorTexts(), QStringList({u"Homebrew couldn't list what it has installed."_s}));
        QCOMPARE(names(model), QStringList({u"Firefox"_s, u"Kate"_s}));
    }

    void testFollowsItsUninstall()
    {
        InstalledModel model;
        model.load(u"flatpak"_s, new FakeListInstalledJob(flatpakApps, 0));
        QTRY_VERIFY(!model.isLoading());
        TaskQueue queue({fake(u"pkexec"_s), u"/usr/bin/zum"_s});
        model.setTaskQueue(&queue);
        QList<int> percents;
        connect(&model, &QAbstractItemModel::dataChanged, this, [&](const QModelIndex &topLeft, const QModelIndex &, const QList<int> &roles) {
            if (topLeft.row() == 1 && roles.contains(InstalledModel::TaskPercentRole)) {
                percents << topLeft.data(InstalledModel::TaskPercentRole).toInt();
            }
        });
        QSignalSpy uninstalled(&queue, &TaskQueue::uninstalled);
        QSignalSpy modelReset(&model, &QAbstractItemModel::modelReset);
        QSignalSpy rowsRemoved(&model, &QAbstractItemModel::rowsRemoved);

        queue.enqueue(TaskQueue::Uninstall, {.source = u"flatpak"_s, .packageId = u"org.kde.kate"_s, .name = u"Kate"_s});
        QVERIFY(model.index(1).data(InstalledModel::IsQueuedRole).toBool());
        QVERIFY(!model.index(0).data(InstalledModel::IsQueuedRole).toBool());
        QVERIFY(!model.index(1).data(InstalledModel::IsTaskRunningRole).toBool());
        QVERIFY(!model.index(1).data(InstalledModel::IsTaskCancellableRole).toBool());
        QCOMPARE(model.index(1).data(InstalledModel::TaskPercentRole).toInt(), -1);
        QVERIFY(uninstalled.wait(10000));

        QCOMPARE(names(model), QStringList({u"Firefox"_s}));
        QCOMPARE(percents, (QList<int>{-1, -1, -1, 40, 100}));
        QVERIFY(modelReset.isEmpty());
        QCOMPARE(rowsRemoved.size(), 1);
        QCOMPARE(rowsRemoved.first().at(1).toInt(), 1);
        QCOMPARE(rowsRemoved.first().at(2).toInt(), 1);
    }

    void testFollowsWhetherItsUninstallRuns()
    {
        InstalledModel model;
        model.load(u"flatpak"_s, new FakeListInstalledJob(flatpakApps, 0));
        QTRY_VERIFY(!model.isLoading());
        TaskQueue queue({fake(u"pkexec"_s), u"/usr/bin/zum"_s});
        model.setTaskQueue(&queue);
        QList<bool> running;
        QList<bool> cancellable;
        connect(&model, &QAbstractItemModel::dataChanged, this, [&](const QModelIndex &topLeft, const QModelIndex &, const QList<int> &roles) {
            if (topLeft.row() == 1 && roles.contains(InstalledModel::IsTaskRunningRole)) {
                running << topLeft.data(InstalledModel::IsTaskRunningRole).toBool();
                cancellable << topLeft.data(InstalledModel::IsTaskCancellableRole).toBool();
            }
        });
        QSignalSpy uninstalled(&queue, &TaskQueue::uninstalled);

        // Okular isn't listed: its uninstall only makes Kate's wait.
        queue.enqueue(TaskQueue::Uninstall, {.source = u"flatpak"_s, .packageId = u"org.kde.okular"_s, .name = u"Okular"_s});
        queue.enqueue(TaskQueue::Uninstall, {.source = u"flatpak"_s, .packageId = u"org.kde.kate"_s, .name = u"Kate"_s});
        QVERIFY(model.index(1).data(InstalledModel::IsQueuedRole).toBool());
        QVERIFY(!model.index(1).data(InstalledModel::IsTaskRunningRole).toBool());
        QVERIFY(model.index(1).data(InstalledModel::IsTaskCancellableRole).toBool());
        QTRY_COMPARE_WITH_TIMEOUT(uninstalled.count(), 2, 10000);

        QCOMPARE(running, (QList<bool>{false, false, true, true, true}));
        QCOMPARE(cancellable, (QList<bool>{true, false, false, false, false}));
    }

    void testUninstalledWhileHidden()
    {
        InstalledModel model;
        model.load(u"flatpak"_s, new FakeListInstalledJob(flatpakApps, 0));
        QTRY_VERIFY(!model.isLoading());
        model.setFilterText(u"fire"_s);
        QCOMPARE(names(model), QStringList({u"Firefox"_s}));
        TaskQueue queue({fake(u"pkexec"_s), u"/usr/bin/zum"_s});
        model.setTaskQueue(&queue);
        QSignalSpy uninstalled(&queue, &TaskQueue::uninstalled);
        QSignalSpy rowsRemoved(&model, &QAbstractItemModel::rowsRemoved);

        queue.enqueue(TaskQueue::Uninstall, {.source = u"flatpak"_s, .packageId = u"org.kde.kate"_s, .name = u"Kate"_s});
        QVERIFY(uninstalled.wait(10000));

        QVERIFY(rowsRemoved.isEmpty());
        QCOMPARE(names(model), QStringList({u"Firefox"_s}));
        model.setFilterText({});
        QCOMPARE(names(model), QStringList({u"Firefox"_s}));
    }

    void testWithoutAQueue()
    {
        InstalledModel model;
        model.load(u"flatpak"_s, new FakeListInstalledJob(flatpakApps, 0));
        QTRY_VERIFY(!model.isLoading());

        QVERIFY(!model.index(1).data(InstalledModel::IsQueuedRole).toBool());
        QVERIFY(!model.index(1).data(InstalledModel::IsTaskRunningRole).toBool());
        QVERIFY(!model.index(1).data(InstalledModel::IsTaskCancellableRole).toBool());
        QCOMPARE(model.index(1).data(InstalledModel::TaskPercentRole).toInt(), -1);
    }

    void testListsItsSourceAgainOnceInstalled()
    {
        FakeJobsInstalledModel model;
        model.load(u"flatpak"_s, new FakeListInstalledJob(flatpakApps, 0));
        model.load(u"brew"_s, new FakeListInstalledJob(brewFormulae, 0));
        QTRY_VERIFY(!model.isLoading());
        model.packagesFound = flatpakApps + QList<Package>{package(u"flatpak"_s, u"org.kde.okular"_s, u"Okular"_s)};
        TaskQueue queue({fake(u"pkexec"_s), u"/usr/bin/zum"_s});
        model.setTaskQueue(&queue);
        QSignalSpy installed(&queue, &TaskQueue::installed);

        queue.enqueue(TaskQueue::Install, {.source = u"flatpak"_s, .packageId = u"org.kde.okular"_s, .name = u"Okular"_s});
        QVERIFY(installed.wait(10000));

        QCOMPARE(model.listedSourceIds, QStringList{u"flatpak"_s});
        QTRY_VERIFY(!model.isLoading());
        QCOMPARE(names(model), QStringList({u"Firefox"_s, u"git"_s, u"htop"_s, u"Kate"_s, u"Okular"_s}));
    }

    void testAFailedInstallListsNothing()
    {
        FakeJobsInstalledModel model;
        model.load(u"flatpak"_s, new FakeListInstalledJob(flatpakApps, 0));
        model.load(u"brew"_s, new FakeListInstalledJob(brewFormulae, 0));
        QTRY_VERIFY(!model.isLoading());
        TaskQueue queue({fake(u"pkexec"_s), u"/usr/bin/zum"_s});
        model.setTaskQueue(&queue);
        QSignalSpy failed(&queue, &TaskQueue::failed);

        queue.enqueue(TaskQueue::Install, {.source = u"flatpak"_s, .packageId = u"broken"_s, .name = u"Broken"_s});
        QVERIFY(failed.wait(10000));

        QVERIFY(model.listedSourceIds.isEmpty());
        QCOMPARE(names(model), QStringList({u"Firefox"_s, u"git"_s, u"htop"_s, u"Kate"_s}));
    }

    void testOnlyASourcesLastJobCounts()
    {
        InstalledModel model;
        auto *replaced = new FakeListInstalledJob(flatpakApps, 100);
        QSignalSpy replacedFinished(replaced, &KJob::result);
        model.load(u"flatpak"_s, replaced);
        model.load(u"flatpak"_s, new FakeListInstalledJob({flatpakApps.first()}, 0));
        QTRY_VERIFY(!model.isLoading());
        QCOMPARE(names(model), QStringList{u"Kate"_s});

        // The replaced one ends later: it changes nothing.
        QVERIFY(replacedFinished.wait());
        QCOMPARE(names(model), QStringList{u"Kate"_s});
        QVERIFY(!model.isLoading());
    }

    void testAJobReplacesItsSourcesPackagesAndError()
    {
        InstalledModel model;
        model.load(u"flatpak"_s, new FakeListInstalledJob({}, 0, u"Flatpak couldn't list what it has installed."_s));
        model.load(u"brew"_s, new FakeListInstalledJob(brewFormulae, 0));
        QTRY_VERIFY(!model.isLoading());
        QCOMPARE(model.errorTexts(), QStringList{u"Flatpak couldn't list what it has installed."_s});

        model.load(u"flatpak"_s, new FakeListInstalledJob(flatpakApps, 0));
        model.load(u"brew"_s, new FakeListInstalledJob({brewFormulae.first()}, 0));
        QTRY_VERIFY(!model.isLoading());
        QCOMPARE(model.errorTexts(), QStringList());
        QCOMPARE(names(model), QStringList({u"Firefox"_s, u"git"_s, u"Kate"_s}));
    }

    void testAFailedJobKeepsItsSourcesPackages()
    {
        InstalledModel model;
        model.load(u"flatpak"_s, new FakeListInstalledJob(flatpakApps, 0));
        QTRY_VERIFY(!model.isLoading());

        model.load(u"flatpak"_s, new FakeListInstalledJob({}, 0, u"Flatpak couldn't list what it has installed."_s));
        QVERIFY(model.isLoading());
        QTRY_VERIFY(!model.isLoading());
        QCOMPARE(model.errorTexts(), QStringList{u"Flatpak couldn't list what it has installed."_s});
        QCOMPARE(names(model), QStringList({u"Firefox"_s, u"Kate"_s}));
    }
};

QTEST_GUILESS_MAIN(InstalledModelTest)
#include "installedmodeltest.moc"
