// Listing the installed formulae: brew info --json=v2 --installed as the
// user, through the shim, with a fake of it.
#include "../../../../../lib/sources/brew/jobs/listinstalledjob.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace Qt::StringLiterals;

class ListInstalledJobTest : public QObject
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

    std::unique_ptr<Brew::ListInstalledJob> runJob()
    {
        auto job = std::make_unique<Brew::ListInstalledJob>(m_paths);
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

    void testListsTheInstalledFormulae()
    {
        writeFile(fake(u"brew-info.out"_s), "{\"formulae\": [{\"name\": \"nodenv\", \"full_name\": \"user/tap/nodenv\", "
                                            "\"desc\": \"Node versions\", \"installed\": [{\"version\": \"1.5.0\"}]}], \"casks\": []}");

        const auto job = runJob();
        QCOMPARE(job->error(), 0);
        QCOMPARE(calls(), QStringList{u"brew[info][--json=v2][--installed]"_s});
        const QList<SearchResult> packages = job->packages();
        QCOMPARE(packages.size(), 1);
        QCOMPARE(packages.at(0).id, u"user/tap/nodenv"_s);
        QCOMPARE(packages.at(0).name, u"nodenv"_s);
        QCOMPARE(packages.at(0).version, u"1.5.0"_s);
        QCOMPARE(packages.at(0).description, u"Node versions"_s);
    }

    void testFailsWhenBrewDoes()
    {
        writeFile(fake(u"fail-brew-info"_s));

        QCOMPARE(runJob()->errorText(), u"Homebrew couldn't list what it has installed."_s);
    }
};

QTEST_GUILESS_MAIN(ListInstalledJobTest)
#include "listinstalledjobtest.moc"
