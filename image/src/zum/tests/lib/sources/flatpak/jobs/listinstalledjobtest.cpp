// Listing Flatpak's installed apps: flatpak list --system --app as the user,
// with a fake of it.
#include "../../../../../lib/sources/flatpak/jobs/listinstalledjob.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

#include <memory>

using namespace Qt::StringLiterals;

class ListInstalledJobTest : public QObject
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

    std::unique_ptr<Flatpak::ListInstalledJob> runJob(const std::function<void(Flatpak::ListInstalledJob *)> &whileRunning = {})
    {
        auto job = std::make_unique<Flatpak::ListInstalledJob>(m_paths);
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

    void testListsEachAppOnce()
    {
        writeFile(fake(u"flatpak-list.out"_s), "org.kde.kate\tKate\t25.08.3\tAdvanced text editor\n"
                                               "org.kde.kate\tKate\t25.08.3\tAdvanced text editor\n");

        const auto job = runJob();
        QCOMPARE(job->error(), 0);
        QCOMPARE(calls(), QStringList{u"flatpak[list][--system][--app][--columns=application,name,version,description]"_s});
        const QList<SearchResult> packages = job->packages();
        QCOMPARE(packages.size(), 1);
        QCOMPARE(packages.at(0).id, u"org.kde.kate"_s);
        QCOMPARE(packages.at(0).version, u"25.08.3"_s);
        QCOMPARE(packages.at(0).shortId, u"kate"_s);
    }

    void testFailsWhenFlatpakDoes()
    {
        writeFile(fake(u"fail-flatpak-list"_s));

        QCOMPARE(runJob()->errorText(), u"Flatpak couldn't list what it has installed."_s);
    }

    void testKeepsTheEventLoopRunning()
    {
        writeFile(fake(u"slow-flatpak-list"_s), "0.5");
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

QTEST_GUILESS_MAIN(ListInstalledJobTest)
#include "listinstalledjobtest.moc"
