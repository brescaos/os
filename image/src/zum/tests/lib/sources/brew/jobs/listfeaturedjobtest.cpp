// Finding the featured formulae: one brew info --json=v2, as the user,
// through a fake of the shim.
#include "../../../../../lib/sources/brew/jobs/listfeaturedjob.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace Qt::StringLiterals;

class ListFeaturedJobTest : public QObject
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

    std::unique_ptr<Brew::ListFeaturedJob> runJob(const QStringList &ids)
    {
        auto job = std::make_unique<Brew::ListFeaturedJob>(ids, m_paths);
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

    void testFindsTheFormulaeInTheListsOrder()
    {
        // brew info sorts them by name.
        writeFile(fake(u"brew-info.out"_s), R"json({"formulae": [
            {"name": "git", "desc": "Distributed revision control system", "versions": {"stable": "2.47.1"},
             "installed": [{"version": "2.47.0"}]},
            {"name": "htop", "desc": "Improved top (interactive process viewer)", "versions": {"stable": "3.3.0"},
             "installed": []}
        ], "casks": []})json");

        const auto job = runJob({u"htop"_s, u"git"_s});
        QCOMPARE(job->error(), 0);
        QCOMPARE(calls(), QStringList{u"brew[info][--json=v2][--formula][htop][git]"_s});
        const QList<FeaturedPackage> formulae = job->packages();
        QCOMPARE(formulae.size(), 2);
        QCOMPARE(formulae.at(0).package.id, u"htop"_s);
        QCOMPARE(formulae.at(0).package.description, u"Improved top (interactive process viewer)"_s);
        QVERIFY(!formulae.at(0).isInstalled);
        const FeaturedPackage &git = formulae.at(1);
        QCOMPARE(git.package.source, u"brew"_s);
        QCOMPARE(git.package.name, u"git"_s);
        QCOMPARE(git.package.version, u"2.47.1"_s);
        QCOMPARE(git.iconPath, QString());
        QVERIFY(git.isInstalled);
    }

    void testRunsNothingWithoutFormulae()
    {
        const auto job = runJob({});
        QCOMPARE(job->error(), 0);
        QVERIFY(job->packages().isEmpty());
        QCOMPARE(calls(), QStringList());
    }

    void testFailsWhenBrewInfoDoes()
    {
        writeFile(fake(u"fail-brew-info"_s));

        QCOMPARE(runJob({u"git"_s})->errorText(), u"Homebrew couldn't say what its featured formulae are."_s);
    }
};

QTEST_GUILESS_MAIN(ListFeaturedJobTest)
#include "listfeaturedjobtest.moc"
