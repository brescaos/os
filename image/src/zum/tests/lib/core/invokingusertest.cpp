// Who ran zum as root: sudo's user, else pkexec's, only as root.
#include "../../../lib/core/invokinguser.h"

#include <QTest>

#include <unistd.h>

using namespace Qt::StringLiterals;

class InvokingUserTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void cleanup()
    {
        qunsetenv("SUDO_UID");
        qunsetenv("PKEXEC_UID");
    }

    void testNoneWhenNotRoot()
    {
        if (geteuid() == 0) {
            QSKIP("only as a user");
        }
        qputenv("SUDO_UID", "1000");
        qputenv("PKEXEC_UID", "1001");
        QVERIFY(!invokingUserId());
    }

    void testSudosOrPkexecsWhenRoot_data()
    {
        QTest::addColumn<QByteArray>("sudoUid");
        QTest::addColumn<QByteArray>("pkexecUid");
        QTest::addColumn<int>("expectedUid");
        QTest::newRow("sudo") << QByteArray("1000") << QByteArray() << 1000;
        QTest::newRow("pkexec") << QByteArray() << QByteArray("1001") << 1001;
        QTest::newRow("both") << QByteArray("1000") << QByteArray("1001") << 1000;
        QTest::newRow("neither") << QByteArray() << QByteArray() << -1;
        QTest::newRow("not a number") << QByteArray("abc") << QByteArray() << -1;
    }

    void testSudosOrPkexecsWhenRoot()
    {
        if (geteuid() != 0) {
            QSKIP("only as root");
        }
        QFETCH(QByteArray, sudoUid);
        QFETCH(QByteArray, pkexecUid);
        QFETCH(int, expectedUid);
        if (!sudoUid.isEmpty()) {
            qputenv("SUDO_UID", sudoUid);
        }
        if (!pkexecUid.isEmpty()) {
            qputenv("PKEXEC_UID", pkexecUid);
        }
        const std::optional<uid_t> uid = invokingUserId();
        QCOMPARE(uid.has_value(), expectedUid >= 0);
        if (uid) {
            QCOMPARE(*uid, uid_t(expectedUid));
        }
    }
};

QTEST_GUILESS_MAIN(InvokingUserTest)
#include "invokingusertest.moc"
