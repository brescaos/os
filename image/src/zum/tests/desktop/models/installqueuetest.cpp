// The app's install queue, with a fake pkexec that plays zum: one install at
// a time in the order asked, the progress and result from zum's JSON Lines,
// each way an install fails, and quitting's clearWaiting().
#include "../../../desktop/models/installqueue.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

#include <unistd.h>

using namespace Qt::StringLiterals;

class InstallQueueTest : public QObject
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

    static QString pkexecCall(const QString &source, const QString &id)
    {
        return u"pkexec[/usr/bin/zum][install][--yes][--format=json][--"_s + source + u"][--]["_s + id + u"]"_s;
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
        InstallQueue queue(fakeZumCommand());
        QSignalSpy installed(&queue, &InstallQueue::installed);
        queue.enqueue(u"flatpak"_s, u"org.kde.kate"_s, u"Kate"_s);
        QVERIFY(installed.wait(10000));

        QCOMPARE(calls(), QStringList{pkexecCall(u"flatpak"_s, u"org.kde.kate"_s)});
        QCOMPARE(installed.first(), (QList<QVariant>{u"flatpak"_s, u"org.kde.kate"_s}));
        QCOMPARE(queue.rowCount(), 0);
        QCOMPARE(queue.property("count").toInt(), 0);
        QVERIFY(!queue.contains(u"flatpak"_s, u"org.kde.kate"_s));
    }

    void testRunsZumInASessionOfItsOwn()
    {
        InstallQueue queue(fakeZumCommand());
        QSignalSpy installed(&queue, &InstallQueue::installed);
        queue.enqueue(u"flatpak"_s, u"org.kde.kate"_s, u"Kate"_s);
        QVERIFY(installed.wait(10000));

        QFile session(fake(u"pkexec.session"_s));
        QVERIFY(session.open(QIODevice::ReadOnly));
        QVERIFY(session.readAll().trimmed() != QByteArray::number(getsid(0)));
    }

    void testFollowsItsPercent()
    {
        InstallQueue queue(fakeZumCommand());
        QList<int> percents;
        connect(&queue, &InstallQueue::packageChanged, this, [&] {
            percents << queue.percent(u"brew"_s, u"git"_s);
        });
        QSignalSpy installed(&queue, &InstallQueue::installed);
        queue.enqueue(u"brew"_s, u"git"_s, u"git"_s);
        QVERIFY(installed.wait(10000));
        QTRY_COMPARE_WITH_TIMEOUT(percents, (QList<int>{-1, -1, 40, 100, -1}), 10000);
    }

    void testRowsTheOneInstallingFirst()
    {
        InstallQueue queue(fakeZumCommand());
        queue.enqueue(u"flatpak"_s, u"org.kde.kate"_s, u"Kate"_s);
        queue.enqueue(u"brew"_s, u"git"_s, u"git"_s);

        QCOMPARE(queue.rowCount(), 2);
        QCOMPARE(queue.property("count").toInt(), 2);
        const QHash<int, QByteArray> roles = queue.roleNames();
        QCOMPARE(roles.size(), 5);
        const auto roleValue = [&](int row, const char *name) {
            return queue.data(queue.index(row), roles.key(name)).toString();
        };
        QCOMPARE(roleValue(0, "source"), u"flatpak"_s);
        QCOMPARE(roleValue(0, "packageId"), u"org.kde.kate"_s);
        QCOMPARE(roleValue(0, "name"), u"Kate"_s);
        QCOMPARE(queue.data(queue.index(0), roles.key("isInstalling")).toBool(), true);
        QCOMPARE(queue.data(queue.index(0), roles.key("percent")).toInt(), -1);
        QCOMPARE(roleValue(1, "source"), u"brew"_s);
        QCOMPARE(roleValue(1, "packageId"), u"git"_s);
        QCOMPARE(roleValue(1, "name"), u"git"_s);
        QCOMPARE(queue.data(queue.index(1), roles.key("isInstalling")).toBool(), false);
        QCOMPARE(queue.data(queue.index(1), roles.key("percent")).toInt(), -1);

        QTRY_COMPARE_WITH_TIMEOUT(queue.rowCount(), 0, 10000);
    }

    void testInstallsOneAtATimeInOrder()
    {
        InstallQueue queue(fakeZumCommand());
        QList<qsizetype> callsWhenInstalled;
        connect(&queue, &InstallQueue::installed, this, [&] {
            callsWhenInstalled << calls().size();
        });
        queue.enqueue(u"flatpak"_s, u"org.kde.kate"_s, u"Kate"_s);
        queue.enqueue(u"flatpak"_s, u"org.kde.okular"_s, u"Okular"_s);
        QTRY_COMPARE_WITH_TIMEOUT(callsWhenInstalled.size(), 2, 10000);

        QCOMPARE(callsWhenInstalled, (QList<qsizetype>{1, 2}));
        QCOMPARE(calls(), (QStringList{pkexecCall(u"flatpak"_s, u"org.kde.kate"_s), pkexecCall(u"flatpak"_s, u"org.kde.okular"_s)}));
    }

    void testEnqueuesAPackageOnce()
    {
        InstallQueue queue(fakeZumCommand());
        QSignalSpy installed(&queue, &InstallQueue::installed);
        queue.enqueue(u"flatpak"_s, u"org.kde.kate"_s, u"Kate"_s);
        queue.enqueue(u"flatpak"_s, u"org.kde.kate"_s, u"Kate"_s);
        QCOMPARE(queue.rowCount(), 1);
        QVERIFY(installed.wait(10000));
        QCOMPARE(calls().size(), 1);
    }

    void testFailsWithWhy_data()
    {
        QTest::addColumn<QString>("id");
        QTest::addColumn<QString>("name");
        QTest::addColumn<QString>("errorText");
        QTest::newRow("install failed") << u"broken"_s << u"Broken"_s << u"Broken couldn't be installed."_s;
        QTest::newRow("zum failed first") << u"missing"_s << u"Missing"_s
                                          << u"Missing couldn't be installed: nothing is called missing."_s;
        QTest::newRow("not authorized") << u"unauthorized"_s << u"Unauthorized"_s
                                        << u"Unauthorized couldn't be installed: only administrators can install apps and terminal tools."_s;
    }

    void testFailsWithWhy()
    {
        QFETCH(QString, id);
        QFETCH(QString, name);
        QFETCH(QString, errorText);
        InstallQueue queue(fakeZumCommand());
        QSignalSpy failed(&queue, &InstallQueue::failed);
        QSignalSpy installed(&queue, &InstallQueue::installed);
        queue.enqueue(u"flatpak"_s, id, name);
        QVERIFY(failed.wait(10000));

        QCOMPARE(failed.count(), 1);
        QCOMPARE(failed.first().first().toString(), errorText);
        QVERIFY(installed.isEmpty());
        QCOMPARE(queue.rowCount(), 0);
    }

    void testDismissedIsNoFailure()
    {
        InstallQueue queue(fakeZumCommand());
        QSignalSpy failed(&queue, &InstallQueue::failed);
        QSignalSpy installed(&queue, &InstallQueue::installed);
        queue.enqueue(u"flatpak"_s, u"dismissed"_s, u"Dismissed"_s);
        QTRY_COMPARE_WITH_TIMEOUT(queue.rowCount(), 0, 10000);
        QTest::qWait(100);

        QVERIFY(failed.isEmpty());
        QVERIFY(installed.isEmpty());
    }

    void testFailsWhenPkexecDoesntRun()
    {
        InstallQueue queue({u"/nonexistent/pkexec"_s, u"/usr/bin/zum"_s});
        QSignalSpy failed(&queue, &InstallQueue::failed);
        queue.enqueue(u"flatpak"_s, u"org.kde.kate"_s, u"Kate"_s);
        QVERIFY(failed.wait(10000));

        QCOMPARE(failed.first().first().toString(), u"Kate couldn't be installed."_s);
        QCOMPARE(queue.rowCount(), 0);
    }

    void testGoesOnAfterAFailure()
    {
        InstallQueue queue(fakeZumCommand());
        QSignalSpy failed(&queue, &InstallQueue::failed);
        QSignalSpy installed(&queue, &InstallQueue::installed);
        queue.enqueue(u"flatpak"_s, u"broken"_s, u"Broken"_s);
        queue.enqueue(u"flatpak"_s, u"org.kde.kate"_s, u"Kate"_s);
        QVERIFY(installed.wait(10000));

        QCOMPARE(installed.first(), (QList<QVariant>{u"flatpak"_s, u"org.kde.kate"_s}));
        QCOMPARE(failed.count(), 1);
        QCOMPARE(calls(), (QStringList{pkexecCall(u"flatpak"_s, u"broken"_s), pkexecCall(u"flatpak"_s, u"org.kde.kate"_s)}));
    }

    void testClearWaitingKeepsTheOneInstalling()
    {
        InstallQueue queue(fakeZumCommand());
        QSignalSpy installed(&queue, &InstallQueue::installed);
        queue.enqueue(u"flatpak"_s, u"org.kde.kate"_s, u"Kate"_s);
        queue.enqueue(u"flatpak"_s, u"org.kde.okular"_s, u"Okular"_s);
        queue.enqueue(u"brew"_s, u"git"_s, u"git"_s);
        QSignalSpy changed(&queue, &InstallQueue::packageChanged);
        queue.clearWaiting();

        QCOMPARE(queue.rowCount(), 1);
        QCOMPARE(queue.data(queue.index(0), InstallQueue::PackageIdRole).toString(), u"org.kde.kate"_s);
        QCOMPARE(queue.property("count").toInt(), 1);
        QCOMPARE(changed.count(), 2);
        QCOMPARE(changed.at(0), (QList<QVariant>{u"flatpak"_s, u"org.kde.okular"_s}));
        QCOMPARE(changed.at(1), (QList<QVariant>{u"brew"_s, u"git"_s}));

        QVERIFY(installed.wait(10000));
        QTest::qWait(100);
        QCOMPARE(calls(), QStringList{pkexecCall(u"flatpak"_s, u"org.kde.kate"_s)});
        QCOMPARE(queue.rowCount(), 0);
    }

    void testClearWaitingWithNothingWaiting()
    {
        InstallQueue queue(fakeZumCommand());
        QSignalSpy countChanged(&queue, &InstallQueue::countChanged);
        queue.clearWaiting();
        QVERIFY(countChanged.isEmpty());
        QCOMPARE(queue.rowCount(), 0);
    }
};

QTEST_GUILESS_MAIN(InstallQueueTest)
#include "installqueuetest.moc"
