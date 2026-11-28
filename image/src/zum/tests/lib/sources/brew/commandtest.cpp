// How a program runs for Homebrew: its environment, its input, its output
// line by line, its result, and stopping a sandboxed one.
#include "../../../../lib/sources/brew/command.h"
#include "../../../../lib/sources/brew/sandbox.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

#include <unistd.h>

using namespace Qt::StringLiterals;

class CommandTest : public QObject
{
    Q_OBJECT

private:
    // Runs command; returns whether it succeeded and the lines it printed.
    std::pair<bool, QStringList> run(Brew::Command *command)
    {
        QStringList lines;
        connect(command, &Brew::Command::output, this, [&lines](const QString &line) {
            lines << line;
        });
        QSignalSpy finished(command, &Brew::Command::finished);
        command->start();
        if (!finished.wait(10000)) {
            qWarning("the command didn't finish");
            return {false, lines};
        }
        return {finished.first().first().toBool(), lines};
    }

    std::pair<bool, QStringList> runAsRoot(const QString &script)
    {
        return run(Brew::Command::asRoot(u"/usr/bin/bash"_s, {u"-c"_s, script}, this));
    }

private Q_SLOTS:
    void testGetsNothingOfZumsEnvironment()
    {
        qputenv("BASH_ENV", "/tmp/evil");
        qputenv("LD_PRELOAD", "/tmp/evil.so");
        const auto [succeeded, lines] = run(Brew::Command::asRoot(u"/usr/bin/env"_s, {}, this));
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
        QCOMPARE(run(Brew::Command::asRoot(program, {}, this)).first, succeeded);
    }

    void testRunsSandboxedAndStopsItsUnit()
    {
        // The fakes keep their state in their own folder: a copy of them.
        QTemporaryDir root;
        const QString fakes = root.filePath(u"fakes"_s);
        QVERIFY(QDir().mkdir(fakes));
        const QDir sources(QStringLiteral(FAKES_DIR));
        for (const QString &name : sources.entryList(QDir::Files)) {
            QVERIFY(QFile::copy(sources.filePath(name), fakes + u'/' + name));
        }
        const Brew::Paths paths{
            .optFolder = root.path(),
            .systemdRun = fakes + u"/systemd-run"_s,
            .systemctl = fakes + u"/systemctl"_s,
        };
        QVERIFY(QDir().mkdir(paths.home()));

        auto *command = Brew::Command::sandboxed(paths, u"zum-brew-test-1"_s, u"/usr/bin/sleep"_s, {u"30"_s}, {u"A=1"_s}, this);
        // Once the fake systemd-run has written its pid.
        QTimer::singleShot(500, command, &Brew::Command::stop);
        QVERIFY(!run(command).first);

        QFile calls(fakes + u"/calls.log"_s);
        QVERIFY(calls.open(QIODevice::ReadOnly));
        QString expected = u"systemd-run"_s;
        for (const QString &argument : Brew::sandboxArguments(paths, u"zum-brew-test-1"_s, u"/usr/bin/sleep"_s, {u"30"_s}, {u"A=1"_s})) {
            expected += u'[' + argument + u']';
        }
        QCOMPARE(QString::fromUtf8(calls.readAll()).split(u'\n', Qt::SkipEmptyParts),
                 (QStringList{expected, u"systemctl[stop][zum-brew-test-1]"_s}));
    }
};

QTEST_GUILESS_MAIN(CommandTest)
#include "commandtest.moc"
