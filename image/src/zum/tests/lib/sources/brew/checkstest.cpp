// What root checks before touching anything of Homebrew's, on a folder of
// the test's (its user plays root and linuxbrew).
#include "../../../../lib/sources/brew/checks.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

#include <sys/stat.h>
#include <unistd.h>

using namespace Qt::StringLiterals;

class ChecksTest : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<QTemporaryDir> m_root;
    Brew::Paths m_paths;
    Brew::Account m_linuxbrew;

    void setMode(const QString &path, mode_t mode)
    {
        QVERIFY(chmod(QFile::encodeName(path).constData(), mode) == 0);
    }

    // path, a folder, replaced by a link to it.
    void replaceWithLink(const QString &path)
    {
        QVERIFY(QDir().rename(path, path + u".real"_s));
        QVERIFY(QFile::link(path + u".real"_s, path));
    }

private Q_SLOTS:
    void init()
    {
        m_root = std::make_unique<QTemporaryDir>();
        QVERIFY(m_root->isValid());
        m_paths = Brew::Paths{
            .optFolder = m_root->filePath(u"opt"_s),
            .binFolder = m_root->filePath(u"bin"_s),
            .shim = u"/usr/libexec/zum/brew"_s,
            .rootUid = getuid(),
            .lastSystemUid = 999,
        };
        QVERIFY(QDir().mkdir(m_paths.optFolder));
        QVERIFY(QDir().mkdir(m_paths.binFolder));
        setMode(m_paths.optFolder, 0755);
        setMode(m_paths.binFolder, 0755);
        setMode(m_root->path(), 0755);
        m_linuxbrew = Brew::Account{.uid = getuid(), .gid = getgid()};
    }

    void testAcceptsFoldersOnlyRootCanChange()
    {
        QCOMPARE(Brew::checkRootFolders(m_paths), QString());
        // Not there yet: the folder it goes in.
        QVERIFY(QDir().rmdir(m_paths.binFolder));
        QCOMPARE(Brew::checkRootFolders(m_paths), QString());
    }

    void testRefusesFoldersSomeoneElseCouldChange_data()
    {
        QTest::addColumn<QString>("folder");
        QTest::addColumn<QString>("change");
        QTest::newRow("/var/opt, writable by its group") << u"opt"_s << u"0775"_s;
        QTest::newRow("/var/opt, writable by others") << u"opt"_s << u"0757"_s;
        QTest::newRow("/var/opt, a link") << u"opt"_s << u"link"_s;
        QTest::newRow("/usr/local/bin, writable by others") << u"bin"_s << u"0757"_s;
        QTest::newRow("/usr/local/bin, a link") << u"bin"_s << u"link"_s;
        QTest::newRow("/usr/local/bin missing, its folder writable by others") << u"."_s << u"0757"_s;
    }

    void testRefusesFoldersSomeoneElseCouldChange()
    {
        QFETCH(QString, folder);
        QFETCH(QString, change);
        const QString path = QDir::cleanPath(m_root->filePath(folder));
        if (folder == u"."_s) {
            QVERIFY(QDir().rmdir(m_paths.binFolder));
        }
        if (change == u"link"_s) {
            replaceWithLink(path);
        } else {
            setMode(path, change.toUInt(nullptr, 8));
        }
        QCOMPARE(Brew::checkRootFolders(m_paths), path + u" must be a folder of root's that only root can write to."_s);
    }

    void testKnowsZumsLink()
    {
        QVERIFY(!Brew::isZumsLink(m_paths));
        QVERIFY(QFile::link(m_paths.shim, m_paths.link()));
        QVERIFY(Brew::isZumsLink(m_paths));
        QVERIFY(QFile::remove(m_paths.link()));
        QVERIFY(QFile::link(u"/usr/bin/true"_s, m_paths.link()));
        QVERIFY(!Brew::isZumsLink(m_paths));
        QVERIFY(QFile::remove(m_paths.link()));
        QFile file(m_paths.link());
        QVERIFY(file.open(QIODevice::WriteOnly));
        QVERIFY(!Brew::isZumsLink(m_paths));
    }

    void testReadsZumsAccount()
    {
        QString error;
        const auto linuxbrew = Brew::readAccount(u"linuxbrew:x:978:977::%1:/usr/sbin/nologin\n"_s.arg(m_paths.home()), m_paths, error);
        QVERIFY(linuxbrew);
        QCOMPARE(linuxbrew->uid, uid_t(978));
        QCOMPARE(linuxbrew->gid, gid_t(977));
        QCOMPARE(error, QString());
    }

    void testRefusesAnAccountThatIsntZums_data()
    {
        QTest::addColumn<QString>("passwdEntry");
        QTest::addColumn<QString>("error");
        const QString unreadable = u"the user linuxbrew can't be read."_s;
        const QString notSystem = u"the user linuxbrew already exists, and isn't a system account: zum doesn't take it over."_s;
        QTest::newRow("a field missing") << u"linuxbrew:x:978:977:@HOME@:/usr/sbin/nologin"_s << unreadable;
        QTest::newRow("another name") << u"linuxbrewx:x:978:977::@HOME@:/usr/sbin/nologin"_s << unreadable;
        QTest::newRow("its uid isn't a number") << u"linuxbrew:x:a:977::@HOME@:/usr/sbin/nologin"_s << unreadable;
        QTest::newRow("root's uid") << u"linuxbrew:x:0:977::@HOME@:/usr/sbin/nologin"_s << notSystem;
        QTest::newRow("a person's uid") << u"linuxbrew:x:1000:977::@HOME@:/usr/sbin/nologin"_s << notSystem;
        QTest::newRow("a login shell") << u"linuxbrew:x:978:977::@HOME@:/bin/bash"_s
                                       << u"the user linuxbrew already exists, and can log in: zum doesn't take it over."_s;
        QTest::newRow("another home") << u"linuxbrew:x:978:977::/home/linuxbrew:/usr/sbin/nologin"_s
                                      << u"the user linuxbrew already exists, and its home isn't @HOME@: zum doesn't take it over."_s;
    }

    void testRefusesAnAccountThatIsntZums()
    {
        QFETCH(QString, passwdEntry);
        QFETCH(QString, error);
        QString actualError;
        QVERIFY(!Brew::readAccount(passwdEntry.replace(u"@HOME@"_s, m_paths.home()), m_paths, actualError));
        QCOMPARE(actualError, error.replace(u"@HOME@"_s, m_paths.home()));
    }

    void testRefusesAnAdministrator_data()
    {
        QTest::addColumn<QString>("wheelEntry");
        QTest::addColumn<bool>("isAdministrator");
        QTest::newRow("no wheel") << QString() << false;
        QTest::newRow("others in wheel") << u"wheel:x:10:admin,linuxbrewx"_s << false;
        QTest::newRow("in wheel") << u"wheel:x:10:admin,linuxbrew\n"_s << true;
        QTest::newRow("wheel its group") << u"wheel:x:977:"_s << true;
    }

    void testRefusesAnAdministrator()
    {
        QFETCH(QString, wheelEntry);
        QFETCH(bool, isAdministrator);
        const Brew::Account linuxbrew{.uid = 978, .gid = 977};
        QCOMPARE(Brew::checkNotInWheel(linuxbrew, wheelEntry),
                 isAdministrator ? u"the user linuxbrew already exists, and is an administrator (group wheel): zum doesn't take it over."_s
                                 : QString());
    }

    void testAcceptsOnlyLinuxbrewsHome_data()
    {
        QTest::addColumn<QString>("change");
        QTest::addColumn<bool>("isAccepted");
        QTest::newRow("its, 0755") << QString() << true;
        QTest::newRow("writable by others") << u"0757"_s << false;
        QTest::newRow("a link") << u"link"_s << false;
        QTest::newRow("a file") << u"file"_s << false;
        QTest::newRow("someone else's") << u"owner"_s << false;
    }

    void testAcceptsOnlyLinuxbrewsHome()
    {
        QFETCH(QString, change);
        QFETCH(bool, isAccepted);
        const QString home = m_paths.home();
        if (change == u"file"_s) {
            QFile file(home);
            QVERIFY(file.open(QIODevice::WriteOnly));
        } else {
            QVERIFY(QDir().mkdir(home));
            setMode(home, 0755);
        }
        if (change == u"link"_s) {
            replaceWithLink(home);
        } else if (change.startsWith(u'0')) {
            setMode(home, change.toUInt(nullptr, 8));
        } else if (change == u"owner"_s) {
            m_linuxbrew.uid += 1;
        }
        QCOMPARE(Brew::checkHome(m_paths, m_linuxbrew),
                 isAccepted ? QString()
                            : home + u" is already there, and isn't the folder of the user linuxbrew: zum doesn't take it over."_s);
    }
};

QTEST_GUILESS_MAIN(ChecksTest)
#include "checkstest.moc"
