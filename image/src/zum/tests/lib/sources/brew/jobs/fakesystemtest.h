// What the jobs' tests share: a folder of the test's with a copy of the fakes
// of every program (tests/fakes/), the paths pointing there, the calls the
// fakes saw, and a job run on it with what it showed.
#pragma once

#include "../../../../../lib/sources/brew/jobs/job.h"
#include "../../../../../lib/sources/brew/sandbox.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <functional>
#include <memory>
#include <sys/stat.h>
#include <unistd.h>

// A call as the fakes write it in calls.log: its name, then each argument in
// brackets.
inline QString call(const QString &program, const QStringList &arguments)
{
    QString line = program;
    for (const QString &argument : arguments) {
        line += u'[' + argument + u']';
    }
    return line;
}

class FakeSystemTest : public QObject
{
protected:
    // The job's sandboxed steps' units start with unitPrefix.
    explicit FakeSystemTest(const QString &unitPrefix)
        : m_unitPrefix(unitPrefix)
    {
    }

    std::unique_ptr<QTemporaryDir> m_root;
    QString m_fakes;
    Brew::Paths m_paths;
    QStringList m_steps;
    QStringList m_warnings;
    QStringList m_output;

    // A new fake system, nothing of Homebrew in it: call it from init().
    void setUpFakeSystem()
    {
        using namespace Qt::StringLiterals;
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
            .userdel = fake(u"userdel"_s),
            .pgrep = fake(u"pgrep"_s),
            .find = fake(u"find"_s),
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
        QFile log(fake(QStringLiteral("calls.log")));
        if (!log.open(QIODevice::ReadOnly)) {
            return {};
        }
        return QString::fromUtf8(log.readAll()).split(u'\n', Qt::SkipEmptyParts);
    }

    // The call of the fake systemd-run for the job's unit-th sandboxed step.
    QString sandboxed(int unit, const QString &program, const QStringList &arguments, const QStringList &environment = {}) const
    {
        const QString unitName = QStringLiteral("%1-%2-%3").arg(m_unitPrefix).arg(QCoreApplication::applicationPid()).arg(unit);
        return call(QStringLiteral("systemd-run"), Brew::sandboxArguments(m_paths, unitName, program, arguments, environment));
    }

    // linuxbrew as useradd would have made it, in passwd.
    void addAccount()
    {
        writeFile(fake(QStringLiteral("passwd")),
                  QStringLiteral("linuxbrew:x:%1:%2::%3:/usr/sbin/nologin\n").arg(getuid()).arg(getgid()).arg(m_paths.home()).toUtf8());
    }

    // Runs a job of the type JobType, made with arguments and the fake
    // system's paths, on it; returns it once it has finished, its error and
    // errorText still there.
    template<typename JobType, typename... Arguments>
    std::unique_ptr<JobType> runJob(const std::function<void(JobType *)> &whileRunning = {}, const Arguments &...arguments)
    {
        using namespace Qt::StringLiterals;
        auto job = std::make_unique<JobType>(arguments..., m_paths);
        job->setAutoDelete(false);
        connect(job.get(), &Brew::Job::stepFinished, this, [this](const QString &text, bool succeeded) {
            m_steps << (succeeded ? u"✓ "_s : u"✗ "_s) + text;
        });
        connect(job.get(), &Brew::Job::warning, this, [this](const QString &text) {
            m_warnings << text;
        });
        connect(job.get(), &Brew::Job::output, this, [this](const QString &line) {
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

private:
    const QString m_unitPrefix;
};
