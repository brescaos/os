// Searching Homebrew: brew search, then one brew info --json for what it
// found, as the user, through the shim, with a fake of it.
#include "../../../../../lib/sources/brew/jobs/searchjob.h"

#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

#include <memory>

using namespace Qt::StringLiterals;

class SearchJobTest : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<QTemporaryDir> m_root;
    Brew::Paths m_paths;
    QStringList m_steps;

    QString fake(const QString &name) const
    {
        return m_root->filePath(name);
    }

    void writeFile(const QString &path, const QByteArray &content = {})
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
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

    std::unique_ptr<Brew::SearchJob> runJob(const std::function<void(Brew::SearchJob *)> &whileRunning = {})
    {
        auto job = std::make_unique<Brew::SearchJob>(u"node"_s, m_paths);
        job->setAutoDelete(false);
        connect(job.get(), &Job::stepFinished, this, [this](const QString &text, bool succeeded) {
            m_steps << (succeeded ? u"✓ "_s : u"✗ "_s) + text;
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
        qputenv("LANGUAGE", "en");
        // The fakes keep their state in their own folder: a copy of them.
        m_root = std::make_unique<QTemporaryDir>();
        QVERIFY(m_root->isValid());
        const QDir sources(QStringLiteral(FAKES_DIR));
        for (const QString &name : sources.entryList(QDir::Files)) {
            QVERIFY(QFile::copy(sources.filePath(name), fake(name)));
        }
        QFile brew(fake(u"brew"_s));
        QVERIFY(brew.open(QIODevice::ReadOnly));
        const QByteArray shim = brew.readAll().replace("@FAKES@", m_root->path().toUtf8());
        brew.close();
        writeFile(fake(u"brew"_s), shim);
        m_paths = Brew::Paths{};
        m_paths.shim = fake(u"brew"_s);
        m_steps.clear();
    }

    void testDescribesWhatItFindsInOneRun()
    {
        writeFile(fake(u"brew-search.out"_s), "node\nnode@20 (disabled)\nuser/tap/nodenv\n\n"
                                              "If you meant \"node\" specifically:\n"
                                              "It was migrated from homebrew/cask to homebrew/core.\n"
                                              "You can install it by running:\n"
                                              "  brew install node\n");
        writeFile(fake(u"brew-info.out"_s), R"({"formulae": [
            {"name": "node", "full_name": "node", "desc": "JavaScript runtime", "versions": {"stable": "23.3.0"}},
            {"name": "node@20", "full_name": "node@20", "desc": "JavaScript runtime 20", "versions": {"stable": "20.18.1"}},
            {"name": "nodenv", "full_name": "user/tap/nodenv", "desc": "Node versions", "versions": {"stable": "1.5.0"}}
        ], "casks": []})");

        const auto job = runJob();
        QCOMPARE(job->error(), 0);
        QCOMPARE(calls(), (QStringList{u"brew[search][--formula][node]"_s,
                                       u"brew[info][--json=v2][--formula][node][node@20][user/tap/nodenv]"_s}));
        const QList<SearchResult> results = job->results();
        QCOMPARE(results.size(), 3);
        QCOMPARE(results.at(2).source, u"brew"_s);
        QCOMPARE(results.at(2).id, u"user/tap/nodenv"_s);
        QCOMPARE(results.at(2).name, u"nodenv"_s);
        QCOMPARE(results.at(2).version, u"1.5.0"_s);
        QCOMPARE(results.at(2).description, u"Node versions"_s);
        QCOMPARE(m_steps, QStringList{u"✓ Homebrew searched"_s});
    }

    void testFindingNothingIsNoError()
    {
        writeFile(fake(u"brew-search.err"_s), "Error: No formulae found for \"node\".\n");
        writeFile(fake(u"fail-brew-search"_s));

        const auto job = runJob();
        QCOMPARE(job->error(), 0);
        QCOMPARE(job->results().size(), 0);
        QCOMPARE(calls(), QStringList{u"brew[search][--formula][node]"_s});
    }

    void testFailsWhenBrewDoes_data()
    {
        QTest::addColumn<QString>("failingCommand");
        QTest::newRow("search") << u"search"_s;
        QTest::newRow("info") << u"info"_s;
    }

    void testFailsWhenBrewDoes()
    {
        QFETCH(QString, failingCommand);
        writeFile(fake(u"brew-search.out"_s), "node\n");
        writeFile(fake(u"fail-brew-"_s + failingCommand));

        const auto job = runJob();
        QCOMPARE(job->errorText(), u"Homebrew couldn't be searched."_s);
        QCOMPARE(m_steps, QStringList{u"✗ Searching Homebrew..."_s});
    }

    void testFailsOnWhatIsntJson()
    {
        writeFile(fake(u"brew-search.out"_s), "node\n");
        writeFile(fake(u"brew-info.out"_s), "Warning: not JSON\n");

        QCOMPARE(runJob()->errorText(), u"Homebrew couldn't be searched."_s);
    }

    void testCancellingTerminatesIt()
    {
        writeFile(fake(u"slow-brew-search"_s), "30");

        QElapsedTimer timer;
        timer.start();
        const auto job = runJob([](Brew::SearchJob *job) {
            QTimer::singleShot(200, job, &Brew::SearchJob::cancel);
        });
        QCOMPARE(job->error(), int(KJob::KilledJobError));
        QVERIFY(timer.elapsed() < 5000);
    }

    void testKeepsTheEventLoopRunning()
    {
        writeFile(fake(u"slow-brew-search"_s), "0.5");
        int ticks = 0;
        QTimer timer;
        connect(&timer, &QTimer::timeout, this, [&ticks] {
            ++ticks;
        });
        timer.start(50);

        QCOMPARE(runJob()->error(), 0);
        QVERIFY2(ticks >= 5, qPrintable(QString::number(ticks)));
    }
};

QTEST_GUILESS_MAIN(SearchJobTest)
#include "searchjobtest.moc"
