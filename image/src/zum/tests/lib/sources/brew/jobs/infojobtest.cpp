// Finding out about a formula: brew info --json=v2 as the user, through the
// shim, with a fake of it.
#include "../../../../../lib/sources/brew/jobs/infojob.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace Qt::StringLiterals;

class InfoJobTest : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<QTemporaryDir> m_root;
    Brew::Paths m_paths;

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

    std::unique_ptr<Brew::InfoJob> runJob()
    {
        const SearchResult node{.source = u"brew"_s, .id = u"node"_s, .name = u"node"_s, .version = u"23.0.0"_s, .description = {}, .shortId = {}};
        auto job = std::make_unique<Brew::InfoJob>(node, m_paths);
        job->setAutoDelete(false);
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
    }

    void testTellsWhatTheFormulaIs()
    {
        // Not a raw string: moc takes the // of a URL in one for a comment.
        writeFile(fake(u"brew-info.out"_s), "{\"formulae\": [{\"name\": \"node\", \"full_name\": \"node\", \"desc\": \"JavaScript runtime\", "
                                            "\"homepage\": \"https://nodejs.org/\", \"license\": \"MIT\", \"versions\": {\"stable\": \"23.3.0\"}, "
                                            "\"dependencies\": [\"c-ares\", \"icu4c@76\"], \"installed\": [{\"version\": \"23.1.0\"}], \"outdated\": true}], \"casks\": []}");

        const auto job = runJob();
        QCOMPARE(job->error(), 0);
        QCOMPARE(calls(), QStringList{u"brew[info][--json=v2][--formula][node]"_s});
        const PackageInfo info = job->info();
        QCOMPARE(info.package.id, u"node"_s);
        QCOMPARE(info.package.version, u"23.3.0"_s);
        QCOMPARE(info.package.description, u"JavaScript runtime"_s);
        QVERIFY(info.isInstalled);
        QCOMPARE(info.installedVersion, u"23.1.0"_s);
        QCOMPARE(info.isUpdateAvailable, std::optional<bool>(true));
        QCOMPARE(info.license, u"MIT"_s);
        QCOMPARE(info.homepage, u"https://nodejs.org/"_s);
        QCOMPARE(info.dependencies, (QStringList{u"c-ares"_s, u"icu4c@76"_s}));
    }

    void testSaysWhenItIsntInstalled()
    {
        writeFile(fake(u"brew-info.out"_s), R"({"formulae": [{"name": "node", "installed": []}], "casks": []})");

        const PackageInfo info = runJob()->info();
        QVERIFY(!info.isInstalled);
        QCOMPARE(info.isUpdateAvailable, std::nullopt);
    }

    void testFailsWhenBrewDoes_data()
    {
        QTest::addColumn<QByteArray>("printed");
        QTest::addColumn<bool>("isFailing");
        QTest::newRow("brew fails") << QByteArray() << true;
        QTest::newRow("not JSON") << QByteArray("Warning: not JSON\n") << false;
        QTest::newRow("no formula") << QByteArray("{\"formulae\": [], \"casks\": []}") << false;
    }

    void testFailsWhenBrewDoes()
    {
        QFETCH(QByteArray, printed);
        QFETCH(bool, isFailing);
        writeFile(fake(u"brew-info.out"_s), printed);
        if (isFailing) {
            writeFile(fake(u"fail-brew-info"_s));
        }

        QCOMPARE(runJob()->errorText(), u"Homebrew couldn't say what node is."_s);
    }
};

QTEST_GUILESS_MAIN(InfoJobTest)
#include "infojobtest.moc"
