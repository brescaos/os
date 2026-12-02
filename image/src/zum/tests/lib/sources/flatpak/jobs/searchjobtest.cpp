// Searching Flatpak: flatpak search --system as the user, with a fake of it.
#include "../../../../../lib/sources/flatpak/jobs/searchjob.h"

#include <QDir>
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
    Flatpak::Paths m_paths;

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

    std::unique_ptr<Flatpak::SearchJob> runJob(const std::function<void(Flatpak::SearchJob *)> &whileRunning = {})
    {
        auto job = std::make_unique<Flatpak::SearchJob>(u"gimp"_s, m_paths);
        job->setAutoDelete(false);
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
        m_paths = Flatpak::Paths{};
        m_paths.flatpak = fake(u"flatpak"_s);
    }

    void testFindsEachAppOnce()
    {
        writeFile(fake(u"flatpak-search.out"_s), "org.gimp.GIMP\tGIMP\t3.0.2\tCreate images\n"
                                                 "org.gimp.GIMP\tGIMP\t3.1.0\tCreate images\n"
                                                 "org.example.Photos\tPhotos\t\tEdit\tphotos\n");

        const auto job = runJob();
        QCOMPARE(job->error(), 0);
        QCOMPARE(calls(), QStringList{u"flatpak[search][--system][--columns=application,name,version,description][gimp]"_s});
        const QList<SearchResult> results = job->results();
        QCOMPARE(results.size(), 2);
        QCOMPARE(results.at(0).source, u"flatpak"_s);
        QCOMPARE(results.at(0).id, u"org.gimp.GIMP"_s);
        QCOMPARE(results.at(0).name, u"GIMP"_s);
        QCOMPARE(results.at(0).version, u"3.0.2"_s);
        QCOMPARE(results.at(0).description, u"Create images"_s);
        QCOMPARE(results.at(0).shortId, u"GIMP"_s);
        QCOMPARE(results.at(1).version, QString());
        QCOMPARE(results.at(1).description, u"Edit photos"_s);
    }

    void testFindingNothingIsNoError()
    {
        writeFile(fake(u"flatpak-search.out"_s), "No matches found\n");

        const auto job = runJob();
        QCOMPARE(job->error(), 0);
        QCOMPARE(job->results().size(), 0);
    }

    void testFailsWhenFlatpakDoes()
    {
        writeFile(fake(u"fail-flatpak-search"_s));

        QCOMPARE(runJob()->errorText(), u"Flatpak couldn't be searched."_s);
    }

    void testKeepsTheEventLoopRunning()
    {
        writeFile(fake(u"slow-flatpak-search"_s), "0.5");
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
