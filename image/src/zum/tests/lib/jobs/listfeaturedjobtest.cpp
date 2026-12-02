// Each source's featured packages, in their list's order: zum's own list and
// one of the test's.
#include "../../../lib/jobs/listfeaturedjob.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class ListFeaturedJobTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void testReadsZumsList()
    {
        const QString path = QStringLiteral(CONFIG_DIR "/featured.conf");
        QCOMPARE(Featured::ids(u"brew"_s, path), (QStringList{u"git"_s, u"htop"_s}));
        const QStringList apps = Featured::ids(u"flatpak"_s, path);
        QCOMPARE(apps.size(), 10);
        QCOMPARE(apps.first(), u"org.mozilla.firefox"_s);
    }

    void testReadsOneIdAndNone()
    {
        QTemporaryDir folder;
        QVERIFY(folder.isValid());
        const QString path = folder.filePath(u"featured.conf"_s);
        QFile list(path);
        QVERIFY(list.open(QIODevice::WriteOnly));
        list.write("[Featured]\nbrew=git\n");
        list.close();

        QCOMPARE(Featured::ids(u"brew"_s, path), QStringList{u"git"_s});
        QCOMPARE(Featured::ids(u"flatpak"_s, path), QStringList());
    }
};

QTEST_GUILESS_MAIN(ListFeaturedJobTest)
#include "listfeaturedjobtest.moc"
