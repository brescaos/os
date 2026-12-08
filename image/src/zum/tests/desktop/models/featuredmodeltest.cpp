// The Explore page's model: its job runs while the event loop does, then its
// packages are its rows, or its error is the model's; with the app's task
// queue (a fake pkexec), a package's install or uninstall shows on its row,
// and its row says it's installed or not once it ends.
#include "../../../desktop/models/featuredmodel.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <QUrl>

#include <algorithm>
#include <memory>

using namespace Qt::StringLiterals;

namespace
{

// Finishes on the event loop with packages, or with errorText.
class FakeListFeaturedJob : public ListFeaturedJob
{
public:
    explicit FakeListFeaturedJob(const QList<FeaturedPackage> &packages, const QString &errorText = {})
        : ListFeaturedJob({}, nullptr)
        , m_packages(packages)
        , m_errorText(errorText)
    {
    }

    void start() override
    {
        QTimer::singleShot(50, this, [this] {
            if (m_errorText.isEmpty()) {
                succeed();
            } else {
                fail(m_errorText);
            }
        });
    }

    QList<FeaturedPackage> packages() const override
    {
        return m_packages;
    }

private:
    const QList<FeaturedPackage> m_packages;
    const QString m_errorText;
};

// Whether a dataChanged covers its row, from its first, and has role.
bool changedRow(const QSignalSpy &spy, int row, int role)
{
    return std::any_of(spy.cbegin(), spy.cend(), [&](const QList<QVariant> &arguments) {
        return arguments.at(0).toModelIndex().row() == row && arguments.at(2).value<QList<int>>().contains(role);
    });
}

Package flatpakPackage(const QString &id, const QString &name)
{
    return {.source = u"flatpak"_s, .id = id, .name = name, .version = {}, .description = {}, .shortId = {}};
}

// Kate, not installed, and Firefox, installed.
QList<FeaturedPackage> fixture()
{
    return {{.package = flatpakPackage(u"org.kde.kate"_s, u"Kate"_s), .iconPath = {}, .isInstalled = false},
            {.package = flatpakPackage(u"org.mozilla.firefox"_s, u"Firefox"_s), .iconPath = {}, .isInstalled = true}};
}

}

class FeaturedModelTest : public QObject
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

    void testShowsThePackagesOnceTheJobFinishes()
    {
        const Package kate{.source = u"flatpak"_s, .id = u"org.kde.kate"_s, .name = u"Kate"_s,
                                .version = u"25.08.3"_s, .description = u"Advanced text editor"_s, .shortId = u"kate"_s};
        const Package git{.source = u"brew"_s, .id = u"git"_s, .name = u"git"_s, .version = {}, .description = {}, .shortId = {}};
        FeaturedModel model;
        QSignalSpy loading(&model, &FeaturedModel::isLoadingChanged);
        model.load(new FakeListFeaturedJob({{.package = kate, .iconPath = u"/icons/kate.png"_s, .isInstalled = true},
                                            {.package = git, .iconPath = {}, .isInstalled = false}}));
        QVERIFY(model.isLoading());
        QCOMPARE(model.rowCount(), 0);

        QVERIFY(loading.wait());
        QVERIFY(!model.isLoading());
        QCOMPARE(model.errorText(), QString());
        QCOMPARE(model.rowCount(), 2);
        const QModelIndex first = model.index(0);
        QCOMPARE(first.data(FeaturedModel::PackageIdRole).toString(), u"org.kde.kate"_s);
        QCOMPARE(first.data(FeaturedModel::NameRole).toString(), u"Kate"_s);
        QCOMPARE(first.data(FeaturedModel::DescriptionRole).toString(), u"Advanced text editor"_s);
        QCOMPARE(first.data(FeaturedModel::IconSourceRole).toUrl(), QUrl(u"file:///icons/kate.png"_s));
        QVERIFY(first.data(FeaturedModel::IsInstalledRole).toBool());
        // No icon: an empty URL, for the card's tile.
        QVERIFY(model.index(1).data(FeaturedModel::IconSourceRole).toUrl().isEmpty());
    }

    void testShowsTheJobsError()
    {
        FeaturedModel model;
        QSignalSpy error(&model, &FeaturedModel::errorTextChanged);
        model.load(new FakeListFeaturedJob({}, u"Flatpak couldn't list what it has installed."_s));

        QVERIFY(error.wait());
        QCOMPARE(model.errorText(), u"Flatpak couldn't list what it has installed."_s);
        QCOMPARE(model.rowCount(), 0);
        QTRY_VERIFY(!model.isLoading());
    }

    void testFollowsItsInstall()
    {
        FeaturedModel model;
        model.load(new FakeListFeaturedJob(fixture()));
        QTRY_VERIFY(!model.isLoading());
        TaskQueue queue({fake(u"pkexec"_s), u"/usr/bin/zum"_s});
        model.setTaskQueue(&queue);
        QList<int> percents;
        connect(&model, &QAbstractItemModel::dataChanged, this, [&](const QModelIndex &topLeft, const QModelIndex &, const QList<int> &roles) {
            if (topLeft.row() == 0 && roles.contains(FeaturedModel::TaskPercentRole)) {
                percents << topLeft.data(FeaturedModel::TaskPercentRole).toInt();
            }
        });
        QSignalSpy installed(&queue, &TaskQueue::installed);
        QSignalSpy modelReset(&model, &QAbstractItemModel::modelReset);

        queue.enqueue(TaskQueue::Install, {.source = u"flatpak"_s, .packageId = u"org.kde.kate"_s, .name = u"Kate"_s});
        const QModelIndex kate = model.index(0);
        QVERIFY(kate.data(FeaturedModel::IsQueuedRole).toBool());
        QCOMPARE(kate.data(FeaturedModel::TaskActionRole).toInt(), int(TaskQueue::Install));
        QVERIFY(!kate.data(FeaturedModel::IsTaskRunningRole).toBool());
        QCOMPARE(kate.data(FeaturedModel::TaskPercentRole).toInt(), -1);
        QVERIFY(!model.index(1).data(FeaturedModel::IsQueuedRole).toBool());
        QVERIFY(installed.wait(10000));

        QVERIFY(kate.data(FeaturedModel::IsInstalledRole).toBool());
        QVERIFY(!kate.data(FeaturedModel::IsQueuedRole).toBool());
        QCOMPARE(kate.data(FeaturedModel::TaskPercentRole).toInt(), -1);
        QCOMPARE(percents, (QList<int>{-1, -1, -1, 40, 100, -1}));
        QVERIFY(modelReset.isEmpty());
    }

    void testFollowsItsUninstall()
    {
        FeaturedModel model;
        model.load(new FakeListFeaturedJob(fixture()));
        QTRY_VERIFY(!model.isLoading());
        TaskQueue queue({fake(u"pkexec"_s), u"/usr/bin/zum"_s});
        model.setTaskQueue(&queue);
        QSignalSpy uninstalled(&queue, &TaskQueue::uninstalled);

        queue.enqueue(TaskQueue::Uninstall, {.source = u"flatpak"_s, .packageId = u"org.mozilla.firefox"_s, .name = u"Firefox"_s});
        QCOMPARE(model.index(1).data(FeaturedModel::TaskActionRole).toInt(), int(TaskQueue::Uninstall));
        QVERIFY(uninstalled.wait(10000));

        QVERIFY(!model.index(1).data(FeaturedModel::IsInstalledRole).toBool());
        QVERIFY(!model.index(1).data(FeaturedModel::IsQueuedRole).toBool());
        QCOMPARE(model.rowCount(), 2);
    }

    void testAWaitingTask()
    {
        FeaturedModel model;
        model.load(new FakeListFeaturedJob(fixture()));
        QTRY_VERIFY(!model.isLoading());
        TaskQueue queue({fake(u"pkexec"_s), u"/usr/bin/zum"_s});
        model.setTaskQueue(&queue);
        QSignalSpy installed(&queue, &TaskQueue::installed);

        // Okular isn't listed: its install only makes Kate's wait.
        queue.enqueue(TaskQueue::Install, {.source = u"flatpak"_s, .packageId = u"org.kde.okular"_s, .name = u"Okular"_s});
        queue.enqueue(TaskQueue::Install, {.source = u"flatpak"_s, .packageId = u"org.kde.kate"_s, .name = u"Kate"_s});
        QVERIFY(model.index(0).data(FeaturedModel::IsQueuedRole).toBool());
        QVERIFY(!model.index(0).data(FeaturedModel::IsTaskRunningRole).toBool());
        QTRY_COMPARE_WITH_TIMEOUT(installed.count(), 2, 10000);

        QVERIFY(model.index(0).data(FeaturedModel::IsInstalledRole).toBool());
    }

    void testFollowsTasksQueuedBeforeAndCancelled()
    {
        FeaturedModel model;
        model.load(new FakeListFeaturedJob(fixture()));
        QTRY_VERIFY(!model.isLoading());
        TaskQueue queue({fake(u"pkexec"_s), u"/usr/bin/zum"_s});
        QSignalSpy installed(&queue, &TaskQueue::installed);
        // Okular isn't listed: it runs, and Kate's install waits.
        queue.enqueue(TaskQueue::Install, {.source = u"flatpak"_s, .packageId = u"org.kde.okular"_s, .name = u"Okular"_s});
        queue.enqueue(TaskQueue::Install, {.source = u"flatpak"_s, .packageId = u"org.kde.kate"_s, .name = u"Kate"_s});
        QSignalSpy dataChanged(&model, &QAbstractItemModel::dataChanged);

        model.setTaskQueue(&queue);

        QVERIFY(dataChanged.count() >= 1);
        const QList<QVariant> firstEmission = dataChanged.first();
        QCOMPARE(firstEmission.at(0).toModelIndex().row(), 0);
        QCOMPARE(firstEmission.at(1).toModelIndex().row(), model.rowCount() - 1);
        QVERIFY(firstEmission.at(2).value<QList<int>>().contains(FeaturedModel::IsQueuedRole));
        QVERIFY(model.index(0).data(FeaturedModel::IsQueuedRole).toBool());
        QVERIFY(!model.index(0).data(FeaturedModel::IsTaskRunningRole).toBool());

        dataChanged.clear();
        queue.cancel(u"flatpak"_s, u"org.kde.kate"_s);
        QVERIFY(changedRow(dataChanged, 0, FeaturedModel::IsQueuedRole));
        QVERIFY(!model.index(0).data(FeaturedModel::IsQueuedRole).toBool());
        QVERIFY(!model.index(0).data(FeaturedModel::IsInstalledRole).toBool());
        QVERIFY(installed.wait(10000));
    }

    void testClearWaitingUnqueuesItsRow()
    {
        FeaturedModel model;
        model.load(new FakeListFeaturedJob(fixture()));
        QTRY_VERIFY(!model.isLoading());
        TaskQueue queue({fake(u"pkexec"_s), u"/usr/bin/zum"_s});
        model.setTaskQueue(&queue);
        QSignalSpy installed(&queue, &TaskQueue::installed);
        queue.enqueue(TaskQueue::Install, {.source = u"flatpak"_s, .packageId = u"org.kde.okular"_s, .name = u"Okular"_s});
        queue.enqueue(TaskQueue::Install, {.source = u"flatpak"_s, .packageId = u"org.kde.kate"_s, .name = u"Kate"_s});
        QSignalSpy dataChanged(&model, &QAbstractItemModel::dataChanged);

        queue.clearWaiting();

        QVERIFY(changedRow(dataChanged, 0, FeaturedModel::IsQueuedRole));
        QVERIFY(!model.index(0).data(FeaturedModel::IsQueuedRole).toBool());
        QVERIFY(installed.wait(10000));
    }

    void testAFailedInstallChangesNothing()
    {
        QList<FeaturedPackage> packages = fixture();
        packages.append({.package = flatpakPackage(u"broken"_s, u"Broken"_s), .iconPath = {}, .isInstalled = false});
        FeaturedModel model;
        model.load(new FakeListFeaturedJob(packages));
        QTRY_VERIFY(!model.isLoading());
        TaskQueue queue({fake(u"pkexec"_s), u"/usr/bin/zum"_s});
        model.setTaskQueue(&queue);
        QSignalSpy failed(&queue, &TaskQueue::failed);

        queue.enqueue(TaskQueue::Install, {.source = u"flatpak"_s, .packageId = u"broken"_s, .name = u"Broken"_s});
        QVERIFY(failed.wait(10000));

        const QModelIndex broken = model.index(2);
        QCOMPARE(broken.data(FeaturedModel::PackageIdRole).toString(), u"broken"_s);
        QVERIFY(!broken.data(FeaturedModel::IsInstalledRole).toBool());
        QVERIFY(!broken.data(FeaturedModel::IsQueuedRole).toBool());
    }

    void testIgnoresAnotherSourcesPackage()
    {
        FeaturedModel model;
        model.load(new FakeListFeaturedJob(fixture()));
        QTRY_VERIFY(!model.isLoading());
        TaskQueue queue({fake(u"pkexec"_s), u"/usr/bin/zum"_s});
        model.setTaskQueue(&queue);
        QSignalSpy installed(&queue, &TaskQueue::installed);

        queue.enqueue(TaskQueue::Install, {.source = u"brew"_s, .packageId = u"org.kde.kate"_s, .name = u"Kate"_s});
        QVERIFY(!model.index(0).data(FeaturedModel::IsQueuedRole).toBool());
        QVERIFY(installed.wait(10000));

        QVERIFY(!model.index(0).data(FeaturedModel::IsInstalledRole).toBool());
    }

    void testWithoutAQueue()
    {
        FeaturedModel model;
        model.load(new FakeListFeaturedJob(fixture()));
        QTRY_VERIFY(!model.isLoading());

        const QModelIndex kate = model.index(0);
        QVERIFY(!kate.data(FeaturedModel::IsQueuedRole).toBool());
        QVERIFY(!kate.data(FeaturedModel::IsTaskRunningRole).toBool());
        QCOMPARE(kate.data(FeaturedModel::TaskPercentRole).toInt(), -1);
        QCOMPARE(kate.data(FeaturedModel::TaskActionRole).toInt(), int(TaskQueue::Install));
    }
};

QTEST_GUILESS_MAIN(FeaturedModelTest)
#include "featuredmodeltest.moc"
