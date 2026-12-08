// How a program runs: its environment, its input, its output line by line,
// its result, stopping one in a unit, and one as the user.
#include "../../../lib/core/command.h"

#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

#include <pwd.h>
#include <unistd.h>

using namespace Qt::StringLiterals;

class CommandTest : public QObject
{
    Q_OBJECT

private:
    // Runs command; returns whether it succeeded and the lines it printed.
    std::pair<bool, QStringList> run(Command *command)
    {
        QStringList lines;
        connect(command, &Command::output, this, [&lines](const QString &line) {
            lines << line;
        });
        QSignalSpy finished(command, &Command::finished);
        command->start();
        if (!finished.wait(10000)) {
            qWarning("the command didn't finish");
            return {false, lines};
        }
        return {finished.first().first().toBool(), lines};
    }

    std::pair<bool, QStringList> runAsRoot(const QString &script)
    {
        return run(Command::asRoot(u"/usr/bin/bash"_s, {u"-c"_s, script}, this));
    }

    // A user's command runs from HOME: it must exist, so the tests that
    // change it give it back.
    const QByteArray m_home = qgetenv("HOME");

private Q_SLOTS:
    void cleanup()
    {
        qputenv("HOME", m_home);
    }

    void testGetsNothingOfZumsEnvironment()
    {
        qputenv("BASH_ENV", "/tmp/evil");
        qputenv("LD_PRELOAD", "/tmp/evil.so");
        const auto [succeeded, lines] = run(Command::asRoot(u"/usr/bin/env"_s, {}, this));
        QVERIFY(succeeded);
        QStringList environment = lines;
        environment.sort();
        QCOMPARE(environment, (QStringList{u"LANG=C.UTF-8"_s, u"PATH=/usr/bin:/usr/sbin"_s}));
    }

    void testReadsNothing()
    {
        const auto [succeeded, lines] = runAsRoot(u"readlink /proc/self/fd/0"_s);
        QVERIFY(succeeded);
        QCOMPARE(lines, QStringList{u"/dev/null"_s});
    }

    void testRunsInASessionOfItsOwn()
    {
        // /proc/<pid>/stat: its 6th field is the session.
        const auto [succeeded, lines] = runAsRoot(u"read -r -a stat </proc/$$/stat; echo \"${stat[5]}\""_s);
        QVERIFY(succeeded);
        QCOMPARE(lines.size(), 1);
        QVERIFY(lines.first().toInt() != getsid(0));
    }

    void testGivesWhatItPrintsLineByLine()
    {
        const auto [succeeded, lines] = runAsRoot(u"printf 'one\\ntwo\\n'; printf 'on stderr\\n' >&2; printf 'unfinished'"_s);
        QVERIFY(succeeded);
        QCOMPARE(lines, (QStringList{u"one"_s, u"two"_s, u"on stderr"_s, u"unfinished"_s}));
    }

    void testSucceedsOnlyWithZero_data()
    {
        QTest::addColumn<QString>("program");
        QTest::addColumn<bool>("succeeded");
        QTest::newRow("exits with 0") << u"/usr/bin/true"_s << true;
        QTest::newRow("exits with 1") << u"/usr/bin/false"_s << false;
        QTest::newRow("isn't there") << u"/nonexistent"_s << false;
    }

    void testSucceedsOnlyWithZero()
    {
        QFETCH(QString, program);
        QFETCH(bool, succeeded);
        QCOMPARE(run(Command::asRoot(program, {}, this)).first, succeeded);
    }

    void testGivesAUsersHomeAndNothingElse()
    {
        QTemporaryDir home;
        QVERIFY(home.isValid());
        qputenv("HOME", QFile::encodeName(home.path()));
        qputenv("LD_PRELOAD", "/tmp/evil.so");
        auto *command = Command::asUser(u"/usr/bin/env"_s, {}, this);
        QSignalSpy finished(command, &Command::finished);
        command->start();
        QVERIFY(finished.wait(10000));
        QStringList environment = command->printed().split(u'\n', Qt::SkipEmptyParts);
        environment.sort();
        QCOMPARE(environment, (QStringList{u"HOME="_s + home.path(), u"LANG=C.UTF-8"_s, u"PATH=/usr/bin:/usr/sbin"_s}));
    }

    void testRunsInTheUsersHome()
    {
        QTemporaryDir home;
        QVERIFY(home.isValid());
        qputenv("HOME", QFile::encodeName(home.path()));
        auto *command = Command::asUser(u"/usr/bin/pwd"_s, {}, this);
        QSignalSpy finished(command, &Command::finished);
        command->start();
        QVERIFY(finished.wait(10000));
        QCOMPARE(command->printed(), home.path() + u'\n');
    }

    void testKeepsAUsersStdoutAsData()
    {
        auto *command = Command::asUser(u"/usr/bin/bash"_s, {u"-c"_s, u"printf '{\\n}'; printf 'warning\\n' >&2"_s}, this);
        QString printed;
        connect(command, &Command::finished, this, [command, &printed] {
            printed = command->printed();
        });
        const auto [succeeded, lines] = run(command);
        QVERIFY(succeeded);
        QCOMPARE(lines, QStringList{u"warning"_s});
        QCOMPARE(printed, u"{\n}"_s);
    }

    void testRunsAsTheUserOfSudoWhenRoot()
    {
        if (geteuid() != 0) {
            QSKIP("only as root");
        }
        qputenv("SUDO_UID", "65534");
        auto *command = Command::asUser(u"/usr/bin/id"_s, {u"-u"_s}, this);
        QSignalSpy finished(command, &Command::finished);
        command->start();
        QVERIFY(finished.wait(10000));
        qunsetenv("SUDO_UID");
        QCOMPARE(command->printed(), u"65534\n"_s);
    }

    void testRunsAsTheUserOfPkexecWhenRoot()
    {
        if (geteuid() != 0) {
            QSKIP("only as root");
        }
        qputenv("PKEXEC_UID", "65534");
        auto *command = Command::asUser(u"/usr/bin/id"_s, {u"-u"_s}, this);
        QSignalSpy finished(command, &Command::finished);
        command->start();
        QVERIFY(finished.wait(10000));
        qunsetenv("PKEXEC_UID");
        QCOMPARE(command->printed(), u"65534\n"_s);
    }

    // pkexec starts zum in root's home, which the user can't read.
    void testRunsInTheHomeOfTheUserOfPkexecWhenRoot()
    {
        if (geteuid() != 0) {
            QSKIP("only as root");
        }
        qputenv("PKEXEC_UID", "65534");
        auto *command = Command::asUser(u"/usr/bin/pwd"_s, {}, this);
        QSignalSpy finished(command, &Command::finished);
        command->start();
        QVERIFY(finished.wait(10000));
        qunsetenv("PKEXEC_UID");
        QCOMPARE(command->printed(), QFile::decodeName(getpwuid(65534)->pw_dir) + u'\n');
    }

    void testStopsOneAsTheUser()
    {
        auto *command = Command::asUser(u"/usr/bin/sleep"_s, {u"30"_s}, this);
        QTimer::singleShot(200, command, &Command::stop);
        QElapsedTimer timer;
        timer.start();
        QVERIFY(!run(command).first);
        QVERIFY(timer.elapsed() < 5000);
    }

    void testRunsInAUnitAndStopsIt()
    {
        // The fakes keep their state in their own folder: a copy of them.
        QTemporaryDir root;
        const QDir sources(QStringLiteral(FAKES_DIR));
        for (const QString &name : sources.entryList(QDir::Files)) {
            QVERIFY(QFile::copy(sources.filePath(name), root.filePath(name)));
        }
        const QStringList systemdRunArguments{u"--unit=zum-test-1"_s, u"--property=WorkingDirectory="_s + root.path(), u"--"_s,
                                              u"/usr/bin/sleep"_s, u"30"_s};

        auto *command = Command::inUnit(root.filePath(u"systemd-run"_s), systemdRunArguments, root.filePath(u"systemctl"_s),
                                        u"zum-test-1"_s, this);
        // Once the fake systemd-run has written its pid.
        QTimer::singleShot(500, command, &Command::stop);
        QVERIFY(!run(command).first);

        QFile calls(root.filePath(u"calls.log"_s));
        QVERIFY(calls.open(QIODevice::ReadOnly));
        QString expected = u"systemd-run"_s;
        for (const QString &argument : systemdRunArguments) {
            expected += u'[' + argument + u']';
        }
        QCOMPARE(QString::fromUtf8(calls.readAll()).split(u'\n', Qt::SkipEmptyParts),
                 (QStringList{expected, u"systemctl[stop][zum-test-1]"_s}));
    }
};

QTEST_GUILESS_MAIN(CommandTest)
#include "commandtest.moc"
