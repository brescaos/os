// Installing Homebrew, step by step, on a folder of the test's with fakes of
// every program (tests/fakes/): what runs, with which arguments, as which
// user, and what's left when something fails.
#include "../../../../../lib/sources/brew/jobs/install.h"
#include "../../../../../lib/sources/brew/sandbox.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

#include <memory>
#include <sys/stat.h>
#include <unistd.h>

using namespace Qt::StringLiterals;

namespace
{

const QString installerUrl = u"https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh"_s;

// A call as the fakes write it in calls.log: its name, then each argument in
// brackets.
QString call(const QString &program, const QStringList &arguments)
{
    QString line = program;
    for (const QString &argument : arguments) {
        line += u'[' + argument + u']';
    }
    return line;
}

}

class InstallTest : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<QTemporaryDir> m_root;
    QString m_fakes;
    Brew::Paths m_paths;
    QStringList m_steps;
    QStringList m_warnings;
    QStringList m_output;

    QString fake(const QString &name) const
    {
        return m_fakes + u'/' + name;
    }

    void writeFile(const QString &path, const QByteArray &content = {})
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Append));
        file.write(content);
    }

    QStringList calls() const
    {
        QFile log(fake(u"calls.log"_s));
        if (!log.open(QIODevice::ReadOnly)) {
            return {};
        }
        return QString::fromUtf8(log.readAll()).split(u'\n', Qt::SkipEmptyParts);
    }

    // The call of the fake systemd-run for the job's unit-th sandboxed step.
    QString sandboxed(int unit, const QString &program, const QStringList &arguments, const QStringList &environment = {}) const
    {
        const QString unitName = u"zum-brew-install-%1-%2"_s.arg(QCoreApplication::applicationPid()).arg(unit);
        return call(u"systemd-run"_s, Brew::sandboxArguments(m_paths, unitName, program, arguments, environment));
    }

    // How root makes sure home is mounted with nosuid.
    QStringList protectingCalls() const
    {
        return {call(u"systemctl"_s, {u"start"_s, u"var-opt-linuxbrew.mount"_s}),
                call(u"findmnt"_s, {u"--noheadings"_s, u"--output"_s, u"OPTIONS"_s, u"--mountpoint"_s, m_paths.home()})};
    }

    // linuxbrew as useradd would have made it, in passwd.
    void addAccount()
    {
        writeFile(fake(u"passwd"_s),
                  u"linuxbrew:x:%1:%2::%3:/usr/sbin/nologin\n"_s.arg(getuid()).arg(getgid()).arg(m_paths.home()).toUtf8());
    }

    // Runs a job on the test's folder; returns it once it has finished, its
    // error and errorText still there.
    std::unique_ptr<Brew::InstallJob> runJob(const std::function<void(Brew::InstallJob *)> &whileRunning = {})
    {
        auto job = std::make_unique<Brew::InstallJob>(m_paths);
        job->setAutoDelete(false);
        connect(job.get(), &Brew::InstallJob::stepFinished, this, [this](const QString &text, bool succeeded) {
            m_steps << (succeeded ? u"✓ "_s : u"✗ "_s) + text;
        });
        connect(job.get(), &Brew::InstallJob::warning, this, [this](const QString &text) {
            m_warnings << text;
        });
        connect(job.get(), &Brew::InstallJob::output, this, [this](const QString &line) {
            m_output << line;
        });
        if (whileRunning) {
            whileRunning(job.get());
        }
        QSignalSpy result(job.get(), &KJob::result);
        job->start();
        if (!result.wait(10000)) {
            qWarning("the job didn't finish");
        }
        return job;
    }

private Q_SLOTS:
    void init()
    {
        qputenv("LANG", "C.UTF-8");
        qputenv("LANGUAGE", "en");
        m_root = std::make_unique<QTemporaryDir>();
        QVERIFY(m_root->isValid());
        m_fakes = m_root->filePath(u"fakes"_s);
        QVERIFY(QDir().mkdir(m_fakes));
        const QDir sources(QStringLiteral(FAKES_DIR));
        for (const QString &name : sources.entryList(QDir::Files)) {
            QVERIFY(QFile::copy(sources.filePath(name), fake(name)));
        }
        writeFile(fake(u"passwd"_s));
        writeFile(fake(u"group"_s));
        // What var-opt-linuxbrew.mount makes it.
        writeFile(fake(u"mount-options"_s), "rw,nosuid,nodev,relatime\n");
        QVERIFY(QDir().mkdir(m_root->filePath(u"opt"_s)));
        QVERIFY(QDir().mkdir(m_root->filePath(u"bin"_s)));
        QVERIFY(chmod(QFile::encodeName(m_root->filePath(u"bin"_s)).constData(), 0755) == 0);

        m_paths = Brew::Paths{
            .optFolder = m_root->filePath(u"opt"_s),
            .binFolder = m_root->filePath(u"bin"_s),
            .shim = u"/usr/libexec/zum/brew"_s,
            .systemdRun = fake(u"systemd-run"_s),
            .getent = fake(u"getent"_s),
            .useradd = fake(u"useradd"_s),
            .install = fake(u"install"_s),
            .curl = fake(u"curl"_s),
            .systemctl = fake(u"systemctl"_s),
            .findmnt = fake(u"findmnt"_s),
            // The folders the test makes are its user's, and so is linuxbrew.
            .rootUid = getuid(),
            .lastSystemUid = getuid(),
        };
        m_steps.clear();
        m_warnings.clear();
        m_output.clear();
    }

    void testInstallsAndEnablesBrew()
    {
        const auto job = runJob();
        QCOMPARE(job->errorText(), QString());
        QCOMPARE(job->error(), 0);

        const QString home = m_paths.home();
        const QStringList installerEnvironment{u"NONINTERACTIVE=1"_s, u"HOMEBREW_NO_SUDO=1"_s, u"HOMEBREW_NO_ANALYTICS=1"_s};
        const QStringList expected{
            // As root: the account, its home.
            call(u"getent"_s, {u"passwd"_s, u"linuxbrew"_s}),
            call(u"useradd"_s,
                 {u"--system"_s, u"--user-group"_s, u"--home-dir"_s, home, u"--no-create-home"_s, u"--shell"_s,
                  u"/usr/sbin/nologin"_s, u"linuxbrew"_s}),
            call(u"getent"_s, {u"passwd"_s, u"linuxbrew"_s}),
            call(u"getent"_s, {u"group"_s, u"wheel"_s}),
            call(u"install"_s, {u"-d"_s, u"-m"_s, u"0755"_s, u"-o"_s, u"linuxbrew"_s, u"-g"_s, u"linuxbrew"_s, home}),
            // No setuid in it, before anything of Homebrew runs.
            protectingCalls().at(0),
            protectingCalls().at(1),
            // Everything of Homebrew as linuxbrew, sandboxed.
            sandboxed(1, m_paths.curl,
                      {u"--proto"_s, u"=https"_s, u"--tlsv1.2"_s, u"-fsSL"_s, u"-o"_s, m_paths.installer(), installerUrl}),
            call(u"curl"_s, {u"--proto"_s, u"=https"_s, u"--tlsv1.2"_s, u"-fsSL"_s, u"-o"_s, m_paths.installer(), installerUrl}),
            sandboxed(2, m_paths.bash, {m_paths.installer(), u"--path="_s + m_paths.prefix()}, installerEnvironment),
            call(u"install.sh"_s, {u"--path="_s + m_paths.prefix()}),
            sandboxed(3, m_paths.rm, {u"-f"_s, u"--"_s, m_paths.installer()}),
            sandboxed(4, m_paths.brew(), {u"analytics"_s, u"off"_s}),
            call(u"brew"_s, {u"analytics"_s, u"off"_s}),
            sandboxed(5, m_paths.brew(), {u"doctor"_s}),
            call(u"brew"_s, {u"doctor"_s}),
        };
        QCOMPARE(calls(), expected);

        QCOMPARE(m_steps,
                 (QStringList{
                     u"✓ User created: linuxbrew"_s,
                     u"✓ Folder created: "_s + home,
                     u"✓ Folder mounted: "_s + m_paths.home(),
                     u"✓ Installer downloaded from "_s + installerUrl,
                     u"✓ Homebrew installed"_s,
                     u"✓ Homebrew checked"_s,
                     u"✓ brew enabled"_s,
                 }));
        QVERIFY(m_warnings.isEmpty());
        QVERIFY(m_output.contains(u"Downloading..."_s));
        QCOMPARE(QFile::symLinkTarget(m_paths.link()), m_paths.shim);
        QVERIFY(!QFile::exists(m_paths.installer()));
    }

    void testRefusesAFolderSomeoneElseCouldChange_data()
    {
        QTest::addColumn<QString>("folder");
        QTest::addColumn<bool>("isLink");
        QTest::addColumn<int>("mode");
        QTest::newRow("/var/opt, writable by its group") << u"opt"_s << false << 0775;
        QTest::newRow("/var/opt, writable by others") << u"opt"_s << false << 0757;
        QTest::newRow("/var/opt, a link") << u"opt"_s << true << 0755;
        QTest::newRow("/usr/local/bin, writable by others") << u"bin"_s << false << 0757;
        QTest::newRow("/usr/local/bin, a link") << u"bin"_s << true << 0755;
    }

    void testRefusesAFolderSomeoneElseCouldChange()
    {
        QFETCH(QString, folder);
        QFETCH(bool, isLink);
        QFETCH(int, mode);
        const QString path = m_root->filePath(folder);
        QVERIFY(chmod(QFile::encodeName(path).constData(), mode) == 0);
        if (isLink) {
            QVERIFY(QDir().rename(path, path + u".real"_s));
            QVERIFY(QFile::link(path + u".real"_s, path));
        }

        const auto job = runJob();
        QCOMPARE(job->errorText(), path + u" must be a folder of root's that only root can write to."_s);
        QCOMPARE(calls(), QStringList());
    }

    void testRefusesABrewThatIsntZums_data()
    {
        QTest::addColumn<bool>("isLink");
        QTest::newRow("a file") << false;
        QTest::newRow("a link to another program") << true;
    }

    void testRefusesABrewThatIsntZums()
    {
        QFETCH(bool, isLink);
        if (isLink) {
            QVERIFY(QFile::link(u"/usr/bin/true"_s, m_paths.link()));
        } else {
            writeFile(m_paths.link(), "#!/bin/sh\n");
        }

        const auto job = runJob();
        QCOMPARE(job->errorText(), m_paths.link() + u" is already there, and isn't zum's: remove it, then run this again."_s);
        QCOMPARE(calls(), QStringList());
    }

    void testRefusesALinuxbrewThatIsntZums_data()
    {
        QTest::addColumn<QString>("passwd");
        QTest::addColumn<QString>("group");
        QTest::addColumn<QString>("error");
        // Before init: @HOME@ is the home of the test's linuxbrew.
        const QString home = u"@HOME@"_s;
        const QString user = u"linuxbrew:x:%1:%2::%3:%4\n"_s;
        const uint uid = getuid();
        const uint gid = getgid();
        QTest::newRow("not a system account") << user.arg(uid + 1).arg(gid).arg(home, u"/usr/sbin/nologin"_s) << QString()
                                              << u"the user linuxbrew already exists, and isn't a system account: zum doesn't take it over."_s;
        QTest::newRow("root's uid") << user.arg(0).arg(gid).arg(home, u"/usr/sbin/nologin"_s) << QString()
                                    << u"the user linuxbrew already exists, and isn't a system account: zum doesn't take it over."_s;
        QTest::newRow("a login shell") << user.arg(uid).arg(gid).arg(home, u"/bin/bash"_s) << QString()
                                       << u"the user linuxbrew already exists, and can log in: zum doesn't take it over."_s;
        QTest::newRow("another home") << user.arg(uid).arg(gid).arg(u"/home/linuxbrew"_s, u"/usr/sbin/nologin"_s) << QString()
                                      << u"the user linuxbrew already exists, and its home isn't %1: zum doesn't take it over."_s.arg(home);
        QTest::newRow("in wheel") << user.arg(uid).arg(gid).arg(home, u"/usr/sbin/nologin"_s) << u"wheel:x:10:admin,linuxbrew\n"_s
                                  << u"the user linuxbrew already exists, and is an administrator (group wheel): zum doesn't take it over."_s;
        QTest::newRow("wheel its group") << user.arg(uid).arg(10).arg(home, u"/usr/sbin/nologin"_s) << u"wheel:x:10:admin\n"_s
                                         << u"the user linuxbrew already exists, and is an administrator (group wheel): zum doesn't take it over."_s;
    }

    void testRefusesALinuxbrewThatIsntZums()
    {
        QFETCH(QString, passwd);
        QFETCH(QString, group);
        QFETCH(QString, error);
        writeFile(fake(u"passwd"_s), passwd.replace(u"@HOME@"_s, m_paths.home()).toUtf8());
        writeFile(fake(u"group"_s), group.toUtf8());

        const auto job = runJob();
        QCOMPARE(job->errorText(), error.replace(u"@HOME@"_s, m_paths.home()));
        for (const QString &call : calls()) {
            QVERIFY2(call.startsWith(u"getent"_s), qPrintable(call));
        }
    }

    void testRefusesAHomeThatIsntLinuxbrews()
    {
        addAccount();
        QVERIFY(QDir().mkdir(m_paths.home()));
        QVERIFY(chmod(QFile::encodeName(m_paths.home()).constData(), 0757) == 0);

        const auto job = runJob();
        QCOMPARE(job->errorText(), m_paths.home() + u" is already there, and isn't the folder of the user linuxbrew: zum doesn't take it over."_s);
        for (const QString &call : calls()) {
            QVERIFY2(call.startsWith(u"getent"_s), qPrintable(call));
        }
    }

    void testOnlyEnablesBrewWhenHomebrewIsInstalled()
    {
        addAccount();
        QVERIFY(QDir().mkpath(m_paths.prefix() + u"/bin"_s));
        writeFile(m_paths.brew());

        const auto job = runJob();
        QCOMPARE(job->error(), 0);
        QCOMPARE(calls(),
                 QStringList({call(u"getent"_s, {u"passwd"_s, u"linuxbrew"_s}), call(u"getent"_s, {u"group"_s, u"wheel"_s})})
                     + protectingCalls());
        QCOMPARE(m_steps,
                 (QStringList{u"✓ Folder mounted: "_s + m_paths.home(), u"✓ Homebrew is already installed"_s,
                              u"✓ brew enabled"_s}));
        QCOMPARE(QFile::symLinkTarget(m_paths.link()), m_paths.shim);

        // Again, with the link there: nothing changes.
        m_steps.clear();
        QCOMPARE(runJob()->error(), 0);
        QCOMPARE(m_steps,
                 (QStringList{u"✓ Folder mounted: "_s + m_paths.home(), u"✓ Homebrew is already installed"_s,
                              u"✓ brew enabled"_s}));
    }

    void testRemovesAnUnfinishedInstallation()
    {
        addAccount();
        QVERIFY(QDir().mkpath(m_paths.prefix() + u"/Library"_s));

        const auto job = runJob();
        QCOMPARE(job->error(), 0);
        QCOMPARE(calls().at(4), sandboxed(1, m_paths.rm, {u"-rf"_s, u"--one-file-system"_s, u"--"_s, m_paths.prefix(), m_paths.installer()}));
        QCOMPARE(m_steps.at(1), u"✓ Unfinished installation removed"_s);
        QVERIFY(!QFile::exists(m_paths.prefix() + u"/Library"_s));
        QVERIFY(QFile::exists(m_paths.brew()));
    }

    void testInstallsNothingWithoutNosuid_data()
    {
        QTest::addColumn<QString>("failing");
        QTest::addColumn<QByteArray>("mountOptions");
        QTest::addColumn<QString>("error");
        QTest::newRow("the mount fails") << u"systemctl-start"_s << QByteArray("rw,nosuid,nodev\n")
                                         << u"the folder %1 couldn't be mounted without setuid."_s;
        QTest::newRow("nothing mounted there") << QString() << QByteArray()
                                               << u"%1 isn't mounted without setuid: zum doesn't install Homebrew in it."_s;
        QTest::newRow("mounted with setuid") << QString() << QByteArray("rw,nodev,relatime\n")
                                             << u"%1 isn't mounted without setuid: zum doesn't install Homebrew in it."_s;
    }

    void testInstallsNothingWithoutNosuid()
    {
        QFETCH(QString, failing);
        QFETCH(QByteArray, mountOptions);
        QFETCH(QString, error);
        if (!failing.isEmpty()) {
            writeFile(fake(u"fail-"_s + failing));
        }
        QVERIFY(QFile::remove(fake(u"mount-options"_s)));
        if (!mountOptions.isEmpty()) {
            writeFile(fake(u"mount-options"_s), mountOptions);
        }

        const auto job = runJob();
        QCOMPARE(job->errorText(), error.arg(m_paths.home()));
        for (const QString &call : calls()) {
            QVERIFY2(!call.startsWith(u"systemd-run"_s), qPrintable(call));
        }
        QVERIFY(!QFileInfo(m_paths.link()).isSymLink());
    }

    void testRemovesWhatWasInstalledWhenAStepFails_data()
    {
        QTest::addColumn<QString>("failing");
        QTest::addColumn<QString>("error");
        QTest::newRow("the download") << u"curl"_s << u"the installer couldn't be downloaded from %1."_s.arg(installerUrl);
        QTest::newRow("the installer") << u"installer"_s << u"Homebrew couldn't be installed."_s;
        QTest::newRow("analytics off") << u"brew-analytics"_s << u"Homebrew's analytics couldn't be turned off."_s;
    }

    void testRemovesWhatWasInstalledWhenAStepFails()
    {
        QFETCH(QString, failing);
        QFETCH(QString, error);
        writeFile(fake(u"fail-"_s + failing));

        const auto job = runJob();
        QCOMPARE(job->errorText(), error);
        QVERIFY(calls().last().startsWith(u"systemd-run"_s));
        QVERIFY(calls().last().endsWith(call(QString(), {u"--"_s, m_paths.rm, u"-rf"_s, u"--one-file-system"_s, u"--"_s,
                                                          m_paths.prefix(), m_paths.installer()})));
        QVERIFY(!QFile::exists(m_paths.prefix()));
        QVERIFY(!QFile::exists(m_paths.installer()));
        // linuxbrew and its home stay, for next time; brew isn't enabled.
        QVERIFY(QFileInfo(m_paths.home()).isDir());
        QVERIFY(QFile(fake(u"passwd"_s)).size() > 0);
        QVERIFY(!QFileInfo(m_paths.link()).isSymLink());
    }

    void testDoctorFindingSomethingIsOnlyInItsOutput()
    {
        writeFile(fake(u"fail-brew-doctor"_s));

        const auto job = runJob();
        QCOMPARE(job->error(), 0);
        QVERIFY(m_warnings.isEmpty());
        QVERIFY(m_output.contains(u"Warning: what brew doctor found"_s));
        QVERIFY(m_steps.contains(u"✓ Homebrew checked"_s));
        QVERIFY(QFile::exists(m_paths.brew()));
        QCOMPARE(QFile::symLinkTarget(m_paths.link()), m_paths.shim);
    }

    void testCancellingStopsTheStepAndRemovesWhatWasInstalled()
    {
        writeFile(fake(u"slow-installer"_s), "30");

        const auto job = runJob([](Brew::InstallJob *job) {
            connect(job, &Brew::InstallJob::stepStarted, job, [job](const QString &text) {
                if (text == u"Installing Homebrew..."_s) {
                    // Once the fake systemd-run has written its pid.
                    QTimer::singleShot(500, job, &Brew::InstallJob::cancel);
                }
            });
        });
        QCOMPARE(job->error(), int(KJob::KilledJobError));
        const QString unit = u"zum-brew-install-%1-2"_s.arg(QCoreApplication::applicationPid());
        QVERIFY(calls().contains(call(u"systemctl"_s, {u"stop"_s, unit})));
        QVERIFY(!QFile::exists(m_paths.installer()));
        QVERIFY(!QFileInfo(m_paths.link()).isSymLink());
    }

    void testKeepsTheEventLoopRunning()
    {
        writeFile(fake(u"slow-installer"_s), "0.5");
        int ticks = 0;
        QTimer timer;
        connect(&timer, &QTimer::timeout, this, [&ticks] {
            ++ticks;
        });
        timer.start(50);

        // The fake installer exits without installing: the job fails, later.
        runJob();
        QVERIFY2(ticks >= 5, qPrintable(QString::number(ticks)));
    }
};

QTEST_GUILESS_MAIN(InstallTest)
#include "installtest.moc"
