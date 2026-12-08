// The app's task queue, with a fake pkexec that plays zum: one install or
// uninstall at a time in the order asked, the progress and result from
// zum's JSON Lines, each way a task fails, cancelling one waiting, and quitting's
// clearWaiting().
#include "../../../desktop/models/taskqueue.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

#include <unistd.h>

using namespace Qt::StringLiterals;

class TaskQueueTest : public QObject
{
    Q_OBJECT

    std::unique_ptr<QTemporaryDir> m_fakes;

    QString fake(const QString &name) const
    {
        return m_fakes->filePath(name);
    }

    QStringList calls() const
    {
        QFile log(fake(u"calls.log"_s));
        if (!log.open(QIODevice::ReadOnly)) {
            return {};
        }
        return QString::fromUtf8(log.readAll()).split(u'\n', Qt::SkipEmptyParts);
    }

    static QString pkexecCall(const QString &zumCommand, const QString &source, const QString &id)
    {
        return u"pkexec[/usr/bin/zum]["_s + zumCommand + u"][--yes][--format=json][--"_s + source + u"][--]["_s + id + u"]"_s;
    }

    QStringList fakeZumCommand() const
    {
        return {fake(u"pkexec"_s), u"/usr/bin/zum"_s};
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

    void testInstallsWithZumAsRoot()
    {
        TaskQueue queue(fakeZumCommand());
        QSignalSpy installed(&queue, &TaskQueue::installed);
        queue.enqueue(TaskQueue::Install, {.source = u"flatpak"_s, .packageId = u"org.kde.kate"_s, .name = u"Kate"_s});
        QVERIFY(installed.wait(10000));

        QCOMPARE(calls(), QStringList{pkexecCall(u"install"_s, u"flatpak"_s, u"org.kde.kate"_s)});
        QCOMPARE(installed.first(), (QList<QVariant>{u"flatpak"_s, u"org.kde.kate"_s}));
        QCOMPARE(queue.rowCount(), 0);
        QCOMPARE(queue.property("count").toInt(), 0);
        QVERIFY(!queue.contains(u"flatpak"_s, u"org.kde.kate"_s));
    }

    void testUninstallsWithZumAsRoot()
    {
        TaskQueue queue(fakeZumCommand());
        QSignalSpy uninstalled(&queue, &TaskQueue::uninstalled);
        QSignalSpy installed(&queue, &TaskQueue::installed);
        queue.enqueue(TaskQueue::Uninstall, {.source = u"flatpak"_s, .packageId = u"org.kde.kate"_s, .name = u"Kate"_s});
        QVERIFY(uninstalled.wait(10000));

        QCOMPARE(calls(), QStringList{pkexecCall(u"uninstall"_s, u"flatpak"_s, u"org.kde.kate"_s)});
        QCOMPARE(uninstalled.first(), (QList<QVariant>{u"flatpak"_s, u"org.kde.kate"_s}));
        QVERIFY(installed.isEmpty());
        QCOMPARE(queue.rowCount(), 0);
        QVERIFY(!queue.contains(u"flatpak"_s, u"org.kde.kate"_s));
    }

    void testRunsZumInASessionOfItsOwn()
    {
        TaskQueue queue(fakeZumCommand());
        QSignalSpy installed(&queue, &TaskQueue::installed);
        queue.enqueue(TaskQueue::Install, {.source = u"flatpak"_s, .packageId = u"org.kde.kate"_s, .name = u"Kate"_s});
        QVERIFY(installed.wait(10000));

        QFile session(fake(u"pkexec.session"_s));
        QVERIFY(session.open(QIODevice::ReadOnly));
        QVERIFY(session.readAll().trimmed() != QByteArray::number(getsid(0)));
    }

    void testFollowsItsPercent_data()
    {
        QTest::addColumn<TaskQueue::Action>("action");
        QTest::newRow("install") << TaskQueue::Install;
        QTest::newRow("uninstall") << TaskQueue::Uninstall;
    }

    void testFollowsItsPercent()
    {
        QFETCH(TaskQueue::Action, action);
        TaskQueue queue(fakeZumCommand());
        QList<int> percents;
        connect(&queue, &TaskQueue::packageChanged, this, [&] {
            percents << queue.percent(u"brew"_s, u"git"_s);
        });
        queue.enqueue(action, {.source = u"brew"_s, .packageId = u"git"_s, .name = u"git"_s});
        QTRY_COMPARE_WITH_TIMEOUT(percents, (QList<int>{-1, -1, -1, 40, 100, -1}), 10000);
    }

    // Until zum says its first phase (here: while another zum holds the
    // lock), it waits, and can't be cancelled: its zum has started.
    void testRunsOnceZumSaysItsPhase()
    {
        QFile locked(fake(u"locked"_s));
        QVERIFY(locked.open(QIODevice::WriteOnly));
        TaskQueue queue(fakeZumCommand());
        QList<bool> running;
        QList<bool> cancellable;
        connect(&queue, &TaskQueue::packageChanged, this, [&] {
            running << queue.isRunning(u"flatpak"_s, u"org.kde.kate"_s);
            cancellable << queue.isCancellable(u"flatpak"_s, u"org.kde.kate"_s);
        });
        queue.enqueue(TaskQueue::Install, {.source = u"flatpak"_s, .packageId = u"org.kde.kate"_s, .name = u"Kate"_s});
        QTest::qWait(300);
        // Enqueued, then started: its zum waits, nothing said yet.
        QCOMPARE(running, (QList<bool>{false, false}));
        QCOMPARE(cancellable, (QList<bool>{true, false}));

        QVERIFY(locked.remove());
        // Running at its first phase, then 40, 100, and it leaves the queue.
        QTRY_COMPARE_WITH_TIMEOUT(running, (QList<bool>{false, false, true, true, true, false}), 10000);
        QCOMPARE(cancellable, (QList<bool>{true, false, false, false, false, false}));
    }

    void testRowsTheOneRunningFirst()
    {
        TaskQueue queue(fakeZumCommand());
        queue.enqueue(TaskQueue::Install,
                      {.source = u"flatpak"_s,
                       .packageId = u"org.kde.kate"_s,
                       .name = u"Kate"_s,
                       .version = u"24.08.1"_s,
                       .description = u"Advanced text editor"_s,
                       .iconSource = u"file:///kate.png"_s});
        queue.enqueue(TaskQueue::Uninstall,
                      {.source = u"brew"_s,
                       .packageId = u"git"_s,
                       .name = u"git"_s,
                       .version = {},
                       .description = u"Distributed revision control system"_s,
                       .iconSource = {}});

        QCOMPARE(queue.rowCount(), 2);
        QCOMPARE(queue.property("count").toInt(), 2);
        const QHash<int, QByteArray> roles = queue.roleNames();
        QCOMPARE(roles.size(), 10);
        const auto roleValue = [&](int row, const char *name) {
            return queue.data(queue.index(row), roles.key(name)).toString();
        };
        QCOMPARE(roleValue(0, "source"), u"flatpak"_s);
        QCOMPARE(roleValue(0, "packageId"), u"org.kde.kate"_s);
        QCOMPARE(roleValue(0, "name"), u"Kate"_s);
        QCOMPARE(roleValue(0, "version"), u"24.08.1"_s);
        QCOMPARE(roleValue(0, "description"), u"Advanced text editor"_s);
        QCOMPARE(roleValue(0, "iconSource"), u"file:///kate.png"_s);
        QCOMPARE(queue.data(queue.index(0), roles.key("taskAction")).toInt(), int(TaskQueue::Install));
        QCOMPARE(queue.data(queue.index(0), roles.key("isRunning")).toBool(), false);
        QCOMPARE(queue.data(queue.index(0), roles.key("isCancellable")).toBool(), false);
        QCOMPARE(queue.data(queue.index(0), roles.key("percent")).toInt(), -1);
        QCOMPARE(roleValue(1, "source"), u"brew"_s);
        QCOMPARE(roleValue(1, "packageId"), u"git"_s);
        QCOMPARE(roleValue(1, "name"), u"git"_s);
        QCOMPARE(roleValue(1, "version"), QString());
        QCOMPARE(roleValue(1, "description"), u"Distributed revision control system"_s);
        QCOMPARE(roleValue(1, "iconSource"), QString());
        QCOMPARE(queue.data(queue.index(1), roles.key("taskAction")).toInt(), int(TaskQueue::Uninstall));
        QCOMPARE(queue.data(queue.index(1), roles.key("isRunning")).toBool(), false);
        QCOMPARE(queue.data(queue.index(1), roles.key("isCancellable")).toBool(), true);
        QCOMPARE(queue.data(queue.index(1), roles.key("percent")).toInt(), -1);

        QTRY_COMPARE_WITH_TIMEOUT(queue.rowCount(), 0, 10000);
    }

    void testRunsOneAtATimeInOrder()
    {
        TaskQueue queue(fakeZumCommand());
        QList<qsizetype> callsWhenInstalled;
        const auto recordCalls = [&] {
            callsWhenInstalled << calls().size();
        };
        connect(&queue, &TaskQueue::installed, this, recordCalls);
        connect(&queue, &TaskQueue::uninstalled, this, recordCalls);
        queue.enqueue(TaskQueue::Install, {.source = u"flatpak"_s, .packageId = u"org.kde.kate"_s, .name = u"Kate"_s});
        queue.enqueue(TaskQueue::Uninstall, {.source = u"flatpak"_s, .packageId = u"org.kde.okular"_s, .name = u"Okular"_s});
        QTRY_COMPARE_WITH_TIMEOUT(callsWhenInstalled.size(), 2, 10000);

        QCOMPARE(callsWhenInstalled, (QList<qsizetype>{1, 2}));
        QCOMPARE(calls(), (QStringList{pkexecCall(u"install"_s, u"flatpak"_s, u"org.kde.kate"_s), pkexecCall(u"uninstall"_s, u"flatpak"_s, u"org.kde.okular"_s)}));
    }

    void testEnqueuesAPackageOnce()
    {
        TaskQueue queue(fakeZumCommand());
        QSignalSpy installed(&queue, &TaskQueue::installed);
        queue.enqueue(TaskQueue::Install, {.source = u"flatpak"_s, .packageId = u"org.kde.kate"_s, .name = u"Kate"_s});
        queue.enqueue(TaskQueue::Uninstall, {.source = u"flatpak"_s, .packageId = u"org.kde.kate"_s, .name = u"Kate"_s});
        QCOMPARE(queue.rowCount(), 1);
        QCOMPARE(queue.data(queue.index(0), TaskQueue::ActionRole).toInt(), int(TaskQueue::Install));
        QVERIFY(installed.wait(10000));
        QCOMPARE(calls().size(), 1);
    }

    void testFailsWithWhy_data()
    {
        QTest::addColumn<TaskQueue::Action>("action");
        QTest::addColumn<QString>("id");
        QTest::addColumn<QString>("name");
        QTest::addColumn<QString>("errorText");
        QTest::newRow("install: install failed") << TaskQueue::Install << u"broken"_s << u"Broken"_s << u"Broken couldn't be installed."_s;
        QTest::newRow("install: zum failed first") << TaskQueue::Install << u"missing"_s << u"Missing"_s
                                                   << u"Missing couldn't be installed: nothing is called missing."_s;
        QTest::newRow("install: only stderr says why")
            << TaskQueue::Install << u"unexplained"_s << u"Unexplained"_s << u"Unexplained couldn't be installed."_s;
        QTest::newRow("install: not authorized")
            << TaskQueue::Install << u"unauthorized"_s << u"Unauthorized"_s
            << u"Unauthorized couldn't be installed: only administrators can install apps and terminal tools."_s;
        QTest::newRow("install: pkexec refused otherwise")
            << TaskQueue::Install << u"noagent"_s << u"NoAgent"_s << u"NoAgent couldn't be installed."_s;
        QTest::newRow("uninstall failed") << TaskQueue::Uninstall << u"broken"_s << u"Broken"_s << u"Broken couldn't be uninstalled."_s;
        QTest::newRow("zum failed first to uninstall") << TaskQueue::Uninstall << u"missing"_s << u"Missing"_s
                                                       << u"Missing couldn't be uninstalled: nothing is called missing."_s;
        QTest::newRow("only stderr says why to uninstall")
            << TaskQueue::Uninstall << u"unexplained"_s << u"Unexplained"_s << u"Unexplained couldn't be uninstalled."_s;
        QTest::newRow("not authorized to uninstall")
            << TaskQueue::Uninstall << u"unauthorized"_s << u"Unauthorized"_s
            << u"Unauthorized couldn't be uninstalled: only administrators can uninstall apps and terminal tools."_s;
        QTest::newRow("pkexec refused otherwise to uninstall")
            << TaskQueue::Uninstall << u"noagent"_s << u"NoAgent"_s << u"NoAgent couldn't be uninstalled."_s;
    }

    void testFailsWithWhy()
    {
        QFETCH(TaskQueue::Action, action);
        QFETCH(QString, id);
        QFETCH(QString, name);
        QFETCH(QString, errorText);
        TaskQueue queue(fakeZumCommand());
        QSignalSpy failed(&queue, &TaskQueue::failed);
        QSignalSpy installed(&queue, &TaskQueue::installed);
        QSignalSpy uninstalled(&queue, &TaskQueue::uninstalled);
        queue.enqueue(action, {.source = u"flatpak"_s, .packageId = id, .name = name});
        QVERIFY(failed.wait(10000));

        QCOMPARE(failed.count(), 1);
        QCOMPARE(failed.first().first().toString(), errorText);
        QVERIFY(installed.isEmpty());
        QVERIFY(uninstalled.isEmpty());
        QCOMPARE(queue.rowCount(), 0);
    }

    void testDismissedIsNoFailure()
    {
        TaskQueue queue(fakeZumCommand());
        QSignalSpy failed(&queue, &TaskQueue::failed);
        QSignalSpy installed(&queue, &TaskQueue::installed);
        queue.enqueue(TaskQueue::Install, {.source = u"flatpak"_s, .packageId = u"dismissed"_s, .name = u"Dismissed"_s});
        QTRY_COMPARE_WITH_TIMEOUT(queue.rowCount(), 0, 10000);
        QTest::qWait(100);

        QVERIFY(failed.isEmpty());
        QVERIFY(installed.isEmpty());
    }

    void testFailsWhenPkexecDoesntRun()
    {
        TaskQueue queue({u"/nonexistent/pkexec"_s, u"/usr/bin/zum"_s});
        QSignalSpy failed(&queue, &TaskQueue::failed);
        queue.enqueue(TaskQueue::Install, {.source = u"flatpak"_s, .packageId = u"org.kde.kate"_s, .name = u"Kate"_s});
        QVERIFY(failed.wait(10000));

        QCOMPARE(failed.first().first().toString(), u"Kate couldn't be installed."_s);
        QCOMPARE(queue.rowCount(), 0);
    }

    void testGoesOnAfterAFailure()
    {
        TaskQueue queue(fakeZumCommand());
        QSignalSpy failed(&queue, &TaskQueue::failed);
        QSignalSpy installed(&queue, &TaskQueue::installed);
        queue.enqueue(TaskQueue::Install, {.source = u"flatpak"_s, .packageId = u"broken"_s, .name = u"Broken"_s});
        queue.enqueue(TaskQueue::Install, {.source = u"flatpak"_s, .packageId = u"org.kde.kate"_s, .name = u"Kate"_s});
        QVERIFY(installed.wait(10000));

        QCOMPARE(installed.first(), (QList<QVariant>{u"flatpak"_s, u"org.kde.kate"_s}));
        QCOMPARE(failed.count(), 1);
        QCOMPARE(calls(), (QStringList{pkexecCall(u"install"_s, u"flatpak"_s, u"broken"_s), pkexecCall(u"install"_s, u"flatpak"_s, u"org.kde.kate"_s)}));
    }

    void testClearWaitingKeepsTheOneRunning()
    {
        TaskQueue queue(fakeZumCommand());
        QSignalSpy installed(&queue, &TaskQueue::installed);
        queue.enqueue(TaskQueue::Install, {.source = u"flatpak"_s, .packageId = u"org.kde.kate"_s, .name = u"Kate"_s});
        queue.enqueue(TaskQueue::Install, {.source = u"flatpak"_s, .packageId = u"org.kde.okular"_s, .name = u"Okular"_s});
        queue.enqueue(TaskQueue::Install, {.source = u"brew"_s, .packageId = u"git"_s, .name = u"git"_s});
        QSignalSpy changed(&queue, &TaskQueue::packageChanged);
        queue.clearWaiting();

        QCOMPARE(queue.rowCount(), 1);
        QCOMPARE(queue.data(queue.index(0), TaskQueue::PackageIdRole).toString(), u"org.kde.kate"_s);
        QCOMPARE(queue.property("count").toInt(), 1);
        QCOMPARE(changed.count(), 2);
        QCOMPARE(changed.at(0), (QList<QVariant>{u"flatpak"_s, u"org.kde.okular"_s}));
        QCOMPARE(changed.at(1), (QList<QVariant>{u"brew"_s, u"git"_s}));

        QVERIFY(installed.wait(10000));
        QTest::qWait(100);
        QCOMPARE(calls(), QStringList{pkexecCall(u"install"_s, u"flatpak"_s, u"org.kde.kate"_s)});
        QCOMPARE(queue.rowCount(), 0);
    }

    void testClearWaitingWithNothingWaiting()
    {
        TaskQueue queue(fakeZumCommand());
        QSignalSpy countChanged(&queue, &TaskQueue::countChanged);
        queue.clearWaiting();
        QVERIFY(countChanged.isEmpty());
        QCOMPARE(queue.rowCount(), 0);
    }

    void testCancelTakesOutAWaitingTask()
    {
        TaskQueue queue(fakeZumCommand());
        QSignalSpy installed(&queue, &TaskQueue::installed);
        QSignalSpy uninstalled(&queue, &TaskQueue::uninstalled);
        queue.enqueue(TaskQueue::Install, {.source = u"flatpak"_s, .packageId = u"org.kde.kate"_s, .name = u"Kate"_s});
        queue.enqueue(TaskQueue::Uninstall, {.source = u"brew"_s, .packageId = u"git"_s, .name = u"git"_s});
        QVERIFY(!queue.isCancellable(u"flatpak"_s, u"org.kde.kate"_s));
        QVERIFY(!queue.isRunning(u"brew"_s, u"git"_s));
        QVERIFY(queue.isCancellable(u"brew"_s, u"git"_s));
        QCOMPARE(queue.action(u"brew"_s, u"git"_s), TaskQueue::Uninstall);
        QSignalSpy changed(&queue, &TaskQueue::packageChanged);
        QSignalSpy countChanged(&queue, &TaskQueue::countChanged);
        queue.cancel(u"brew"_s, u"git"_s);

        QCOMPARE(queue.rowCount(), 1);
        QVERIFY(!queue.contains(u"brew"_s, u"git"_s));
        QCOMPARE(countChanged.count(), 1);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(changed.first(), (QList<QVariant>{u"brew"_s, u"git"_s}));

        QVERIFY(installed.wait(10000));
        QTest::qWait(100);
        QCOMPARE(calls(), QStringList{pkexecCall(u"install"_s, u"flatpak"_s, u"org.kde.kate"_s)});
        QVERIFY(uninstalled.isEmpty());
        QCOMPARE(queue.rowCount(), 0);
    }

    void testCancelLeavesTheOneRunning()
    {
        TaskQueue queue(fakeZumCommand());
        QSignalSpy installed(&queue, &TaskQueue::installed);
        queue.enqueue(TaskQueue::Install, {.source = u"flatpak"_s, .packageId = u"org.kde.kate"_s, .name = u"Kate"_s});
        QSignalSpy changed(&queue, &TaskQueue::packageChanged);
        QSignalSpy countChanged(&queue, &TaskQueue::countChanged);
        queue.cancel(u"flatpak"_s, u"org.kde.kate"_s);

        QCOMPARE(queue.rowCount(), 1);
        QVERIFY(!queue.isCancellable(u"flatpak"_s, u"org.kde.kate"_s));
        QVERIFY(changed.isEmpty());
        QVERIFY(countChanged.isEmpty());
        QVERIFY(installed.wait(10000));
        QCOMPARE(installed.first(), (QList<QVariant>{u"flatpak"_s, u"org.kde.kate"_s}));
    }

    void testCancelWithoutTheTask()
    {
        TaskQueue queue(fakeZumCommand());
        QSignalSpy countChanged(&queue, &TaskQueue::countChanged);
        queue.cancel(u"flatpak"_s, u"org.kde.kate"_s);

        QVERIFY(countChanged.isEmpty());
        QCOMPARE(queue.rowCount(), 0);
        QVERIFY(!queue.isRunning(u"flatpak"_s, u"org.kde.kate"_s));
        QVERIFY(!queue.isCancellable(u"flatpak"_s, u"org.kde.kate"_s));
        QCOMPARE(queue.action(u"flatpak"_s, u"org.kde.kate"_s), TaskQueue::Install);
    }
};

QTEST_GUILESS_MAIN(TaskQueueTest)
#include "taskqueuetest.moc"
