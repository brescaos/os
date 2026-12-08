// A package's page's details: its job runs while the event loop does, then
// what it found is theirs, or its error; a homepage only if it's the web's,
// and screenshots only if they're Flathub's; whether its package is queued
// to install or uninstall, its action,
// whether it runs and its percent, with a fake pkexec; once installed, its
// installed version the catalog's; what its install or uninstall left
// outlives a job that read the package before it ended, even a failed one,
// but not one started after it.
#include "../../../desktop/models/packagedetails.h"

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

// Finishes on the event loop with info, or with errorText.
class FakeInfoJob : public InfoJob
{
public:
    explicit FakeInfoJob(const PackageInfo &info, const QString &errorText = {})
        : InfoJob(info.package, nullptr)
        , m_info(info)
        , m_errorText(errorText)
    {
    }

    void start() override
    {
        QTimer::singleShot(50, this, &FakeInfoJob::finish);
    }

    PackageInfo info() const override
    {
        return m_info;
    }

protected:
    void finish()
    {
        if (m_errorText.isEmpty()) {
            succeed();
        } else {
            fail(m_errorText);
        }
    }

private:
    const PackageInfo m_info;
    const QString m_errorText;
};

// Finishes, with info or errorText, only when the test calls finish(): a
// job that read the package before a task ended, and finishes after it.
class HeldInfoJob : public FakeInfoJob
{
public:
    using FakeInfoJob::FakeInfoJob;
    using FakeInfoJob::finish;

    void start() override
    {
    }
};

PackageInfo gitInfo(const QString &homepage)
{
    return {.package = {.source = u"brew"_s, .id = u"git"_s, .name = u"git"_s, .version = u"2.52.0"_s,
                        .description = u"Distributed revision control system"_s, .shortId = {}},
            .isInstalled = true,
            .installedVersion = u"2.51.2"_s,
            .isUpdateAvailable = true,
            .license = u"GPL-2.0-only"_s,
            .downloadSize = {},
            .homepage = homepage,
            .fullDescription = u"Git is a free and open source distributed version control system."_s,
            .dependencies = {u"gettext"_s, u"pcre2"_s}};
}

// Kate as its job finds it, installed (an older version, with an update)
// or not.
PackageInfo kateInfo(bool isInstalled)
{
    return {.package = {.source = u"flatpak"_s, .id = u"org.kde.kate"_s, .name = u"Kate"_s, .version = u"24.08.1"_s,
                        .description = {}, .shortId = {}},
            .isInstalled = isInstalled,
            .installedVersion = isInstalled ? u"24.08.0"_s : QString(),
            .isUpdateAvailable = isInstalled};
}

}

class PackageDetailsTest : public QObject
{
    Q_OBJECT

    std::unique_ptr<QTemporaryDir> m_fakes;

    QString fake(const QString &name) const
    {
        return m_fakes->filePath(name);
    }

    // The package of the fake pkexec's queue, whose details follow it.
    void setUpKate(PackageDetails &details, TaskQueue &queue)
    {
        details.setProperty("source", u"flatpak"_s);
        details.setProperty("packageId", u"org.kde.kate"_s);
        details.setProperty("name", u"Kate"_s);
        details.setTaskQueue(&queue);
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

    void testShowsTheInfoOnceTheJobFinishes()
    {
        PackageDetails details;
        QSignalSpy loading(&details, &PackageDetails::isLoadingChanged);
        details.load(new FakeInfoJob(gitInfo(u"https://git-scm.com"_s)));
        QVERIFY(details.isLoading());
        QVERIFY(!details.isInstalled());

        QVERIFY(loading.wait());
        QVERIFY(!details.isLoading());
        QCOMPARE(details.errorText(), QString());
        QCOMPARE(details.version(), u"2.52.0"_s);
        QVERIFY(details.isInstalled());
        QCOMPARE(details.installedVersion(), u"2.51.2"_s);
        QVERIFY(details.isUpdateAvailable());
        QCOMPARE(details.license(), u"GPL-2.0-only"_s);
        QCOMPARE(details.downloadSize(), QString());
        QCOMPARE(details.homepage(), QUrl(u"https://git-scm.com"_s));
        QCOMPARE(details.dependencies(), QStringList({u"gettext"_s, u"pcre2"_s}));
        QCOMPARE(details.fullDescription(), u"Git is a free and open source distributed version control system."_s);
        QCOMPARE(details.property("description").toString(), u"Distributed revision control system"_s);
    }

    void testShowsTheJobsError()
    {
        PackageDetails details;
        QSignalSpy error(&details, &PackageDetails::errorTextChanged);
        details.load(new FakeInfoJob(gitInfo({}), u"Homebrew couldn't say what git is."_s));

        QVERIFY(error.wait());
        QCOMPARE(details.errorText(), u"Homebrew couldn't say what git is."_s);
        QVERIFY(!details.isInstalled());
        QTRY_VERIFY(!details.isLoading());
    }

    void testScreenshotsOnlyFromFlathub()
    {
        PackageInfo info = gitInfo({});
        info.screenshots = {u"https://dl.flathub.org/media/1/624.png"_s, u"http://dl.flathub.org/media/2/624.png"_s,
                            u"https://example.org/screenshot.png"_s, u"file:///etc/passwd"_s};
        PackageDetails details;
        QSignalSpy infoChanged(&details, &PackageDetails::infoChanged);
        details.load(new FakeInfoJob(info));

        QVERIFY(infoChanged.wait());
        QCOMPARE(details.screenshots(), QList<QUrl>({QUrl(u"https://dl.flathub.org/media/1/624.png"_s)}));
    }

    void testHomepageOnlyFromTheWeb_data()
    {
        QTest::addColumn<QString>("homepage");
        QTest::addColumn<QUrl>("shown");
        QTest::newRow("https") << u"https://git-scm.com"_s << QUrl(u"https://git-scm.com"_s);
        QTest::newRow("http") << u"http://example.org"_s << QUrl(u"http://example.org"_s);
        QTest::newRow("file") << u"file:///etc/passwd"_s << QUrl();
        QTest::newRow("javascript") << u"javascript:alert(1)"_s << QUrl();
        QTest::newRow("none") << QString() << QUrl();
    }

    void testHomepageOnlyFromTheWeb()
    {
        QFETCH(QString, homepage);
        QFETCH(QUrl, shown);
        PackageDetails details;
        QSignalSpy info(&details, &PackageDetails::infoChanged);
        details.load(new FakeInfoJob(gitInfo(homepage)));

        QVERIFY(info.wait());
        QCOMPARE(details.homepage(), shown);
    }

    void testFollowsItsInstall()
    {
        TaskQueue queue({fake(u"pkexec"_s), u"/usr/bin/zum"_s});
        PackageDetails details;
        setUpKate(details, queue);
        QList<int> percents;
        QList<bool> queued;
        QList<bool> running;
        QList<bool> cancellable;
        connect(&details, &PackageDetails::taskStateChanged, this, [&] {
            percents << details.taskPercent();
            queued << details.isQueued();
            running << details.isTaskRunning();
            cancellable << details.isTaskCancellable();
        });
        QSignalSpy infoChanged(&details, &PackageDetails::infoChanged);
        QVERIFY(!details.isQueued());

        queue.enqueue(TaskQueue::Install, {.source = u"flatpak"_s, .packageId = u"org.kde.kate"_s, .name = u"Kate"_s});
        QVERIFY(details.isQueued());
        QCOMPARE(details.taskAction(), TaskQueue::Install);
        QVERIFY(infoChanged.wait(10000));
        QTRY_VERIFY_WITH_TIMEOUT(!details.isQueued(), 10000);

        QCOMPARE(percents, (QList<int>{-1, -1, -1, 40, 100, -1}));
        QCOMPARE(queued, (QList<bool>{true, true, true, true, true, false}));
        QCOMPARE(running, (QList<bool>{false, false, true, true, true, false}));
        QCOMPARE(cancellable, (QList<bool>{true, false, false, false, false, false}));
        QVERIFY(details.isInstalled());
        QCOMPARE(details.taskPercent(), -1);
    }

    void testInstalledVersionIsTheCatalogs()
    {
        TaskQueue queue({fake(u"pkexec"_s), u"/usr/bin/zum"_s});
        PackageDetails details;
        setUpKate(details, queue);
        QSignalSpy infoChanged(&details, &PackageDetails::infoChanged);
        details.load(new FakeInfoJob({.package = {.source = u"flatpak"_s, .id = u"org.kde.kate"_s, .name = u"Kate"_s,
                                                  .version = u"24.08.1"_s, .description = {}, .shortId = {}}}));
        QVERIFY(infoChanged.wait());
        QVERIFY(!details.isInstalled());

        queue.enqueue(TaskQueue::Install, {.source = u"flatpak"_s, .packageId = u"org.kde.kate"_s, .name = u"Kate"_s});
        QVERIFY(infoChanged.wait(10000));

        QVERIFY(details.isInstalled());
        QCOMPARE(details.installedVersion(), u"24.08.1"_s);
    }

    void testFollowsItsUninstall()
    {
        TaskQueue queue({fake(u"pkexec"_s), u"/usr/bin/zum"_s});
        PackageDetails details;
        details.setProperty("source", u"brew"_s);
        details.setProperty("packageId", u"git"_s);
        details.setProperty("name", u"git"_s);
        details.setTaskQueue(&queue);
        QSignalSpy infoChanged(&details, &PackageDetails::infoChanged);
        details.load(new FakeInfoJob(gitInfo({})));
        QVERIFY(infoChanged.wait());
        QVERIFY(details.isInstalled());
        QList<int> percents;
        connect(&details, &PackageDetails::taskStateChanged, this, [&] {
            percents << details.taskPercent();
        });

        queue.enqueue(TaskQueue::Uninstall, {.source = u"brew"_s, .packageId = u"git"_s, .name = u"git"_s});
        QVERIFY(details.isQueued());
        QCOMPARE(details.taskAction(), TaskQueue::Uninstall);
        QVERIFY(!details.isTaskCancellable());
        QVERIFY(infoChanged.wait(10000));
        QTRY_VERIFY_WITH_TIMEOUT(!details.isQueued(), 10000);

        QCOMPARE(percents, (QList<int>{-1, -1, -1, 40, 100, -1}));
        QVERIFY(!details.isInstalled());
        QVERIFY(details.installedVersion().isEmpty());
        QVERIFY(!details.isUpdateAvailable());
        QVERIFY(!details.isTaskRunning());
    }

    void testItsInstallOutlivesAnOlderJob()
    {
        TaskQueue queue({fake(u"pkexec"_s), u"/usr/bin/zum"_s});
        PackageDetails details;
        setUpKate(details, queue);
        auto *job = new HeldInfoJob(kateInfo(false));
        details.load(job);
        QSignalSpy installed(&queue, &TaskQueue::installed);

        queue.enqueue(TaskQueue::Install, {.source = u"flatpak"_s, .packageId = u"org.kde.kate"_s, .name = u"Kate"_s});
        QVERIFY(installed.wait(10000));
        QVERIFY(details.isLoading());
        job->finish();

        QVERIFY(!details.isLoading());
        QVERIFY(details.isInstalled());
        QCOMPARE(details.installedVersion(), u"24.08.1"_s);
    }

    void testItsUninstallOutlivesAnOlderJob()
    {
        TaskQueue queue({fake(u"pkexec"_s), u"/usr/bin/zum"_s});
        PackageDetails details;
        setUpKate(details, queue);
        auto *job = new HeldInfoJob(kateInfo(true));
        details.load(job);
        QSignalSpy uninstalled(&queue, &TaskQueue::uninstalled);

        queue.enqueue(TaskQueue::Uninstall, {.source = u"flatpak"_s, .packageId = u"org.kde.kate"_s, .name = u"Kate"_s});
        QVERIFY(uninstalled.wait(10000));
        QVERIFY(details.isLoading());
        job->finish();

        QVERIFY(!details.isLoading());
        QVERIFY(!details.isInstalled());
        QVERIFY(details.installedVersion().isEmpty());
        QVERIFY(!details.isUpdateAvailable());
    }

    void testItsLastTaskOutlivesAnOlderJob()
    {
        TaskQueue queue({fake(u"pkexec"_s), u"/usr/bin/zum"_s});
        PackageDetails details;
        setUpKate(details, queue);
        auto *job = new HeldInfoJob(kateInfo(true));
        details.load(job);
        QSignalSpy uninstalled(&queue, &TaskQueue::uninstalled);
        QSignalSpy installed(&queue, &TaskQueue::installed);
        const TaskPackage kate{.source = u"flatpak"_s, .packageId = u"org.kde.kate"_s, .name = u"Kate"_s};

        queue.enqueue(TaskQueue::Uninstall, kate);
        QVERIFY(uninstalled.wait(10000));
        queue.enqueue(TaskQueue::Install, kate);
        QVERIFY(installed.wait(10000));
        QVERIFY(details.isLoading());
        job->finish();

        QVERIFY(!details.isLoading());
        QVERIFY(details.isInstalled());
        QCOMPARE(details.installedVersion(), u"24.08.1"_s);
        QVERIFY(!details.isUpdateAvailable());
    }

    void testAFailedJobKeepsWhatItsTaskLeft()
    {
        TaskQueue queue({fake(u"pkexec"_s), u"/usr/bin/zum"_s});
        PackageDetails details;
        setUpKate(details, queue);
        auto *job = new HeldInfoJob(kateInfo(false), u"Flathub couldn't say what Kate is."_s);
        details.load(job);
        QSignalSpy installed(&queue, &TaskQueue::installed);

        queue.enqueue(TaskQueue::Install, {.source = u"flatpak"_s, .packageId = u"org.kde.kate"_s, .name = u"Kate"_s});
        QVERIFY(installed.wait(10000));
        QVERIFY(details.isLoading());
        job->finish();

        QVERIFY(!details.isLoading());
        QCOMPARE(details.errorText(), u"Flathub couldn't say what Kate is."_s);
        QVERIFY(details.isInstalled());
    }

    void testAJobStartedAfterItsTaskShowsWhatItFinds()
    {
        TaskQueue queue({fake(u"pkexec"_s), u"/usr/bin/zum"_s});
        PackageDetails details;
        setUpKate(details, queue);
        QSignalSpy installed(&queue, &TaskQueue::installed);
        queue.enqueue(TaskQueue::Install, {.source = u"flatpak"_s, .packageId = u"org.kde.kate"_s, .name = u"Kate"_s});
        QVERIFY(installed.wait(10000));

        // Uninstalled since, outside Zum.
        auto *job = new HeldInfoJob(kateInfo(false));
        details.load(job);
        job->finish();

        QVERIFY(!details.isInstalled());
    }

    void testIgnoresOtherPackagesTasks()
    {
        TaskQueue queue({fake(u"pkexec"_s), u"/usr/bin/zum"_s});
        PackageDetails details;
        setUpKate(details, queue);
        QSignalSpy taskStateChanged(&details, &PackageDetails::taskStateChanged);
        QSignalSpy infoChanged(&details, &PackageDetails::infoChanged);
        QSignalSpy installed(&queue, &TaskQueue::installed);

        queue.enqueue(TaskQueue::Install, {.source = u"flatpak"_s, .packageId = u"org.kde.okular"_s, .name = u"Okular"_s});
        QVERIFY(installed.wait(10000));

        QVERIFY(taskStateChanged.isEmpty());
        QVERIFY(infoChanged.isEmpty());
        QVERIFY(!details.isInstalled());
    }

    void testWithoutAQueue()
    {
        PackageDetails details;
        QVERIFY(!details.isQueued());
        QCOMPARE(details.taskPercent(), -1);
        QVERIFY(!details.isTaskRunning());
        QVERIFY(!details.isTaskCancellable());
        QCOMPARE(details.taskAction(), TaskQueue::Install);
    }
};

QTEST_GUILESS_MAIN(PackageDetailsTest)
#include "packagedetailstest.moc"
