// Finding out about an app: flatpak remote-info, then flatpak info, as the
// user, with a fake of flatpak.
#include "../../../../../lib/sources/flatpak/jobs/info.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace Qt::StringLiterals;

class InfoTest : public QObject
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

    std::unique_ptr<Flatpak::InfoJob> runJob()
    {
        const SearchResult firefox{.source = u"flatpak"_s, .id = u"org.mozilla.firefox"_s, .name = u"Firefox"_s,
                                   .version = u"132.0"_s, .description = u"Fast, Private & Safe Web Browser"_s, .shortId = u"firefox"_s};
        auto job = std::make_unique<Flatpak::InfoJob>(firefox, m_paths);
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
        m_paths = Flatpak::Paths{};
        m_paths.flatpak = fake(u"flatpak"_s);
        writeFile(fake(u"flatpak-remote-info.out"_s), "\nFirefox - Fast, Private & Safe Web Browser\n\n"
                                                      "        ID: org.mozilla.firefox\n"
                                                      "   Version: 133.0\n"
                                                      "   License: MPL-2.0\n"
                                                      "  Download: 105.2 MB\n"
                                                      " Installed: 250.1 MB\n");
    }

    void testTellsWhatTheAppIsAndWhetherItsInstalled()
    {
        writeFile(fake(u"flatpak-info.out"_s), "   Version: 132.0\n");

        const auto job = runJob();
        QCOMPARE(job->error(), 0);
        QCOMPARE(calls(), (QStringList{u"flatpak[remote-info][--system][flathub][org.mozilla.firefox]"_s,
                                       u"flatpak[info][--system][org.mozilla.firefox]"_s}));
        const PackageInfo info = job->info();
        QCOMPARE(info.package.name, u"Firefox"_s);
        QCOMPARE(info.package.version, u"133.0"_s);
        QCOMPARE(info.package.description, u"Fast, Private & Safe Web Browser"_s);
        QCOMPARE(info.license, u"MPL-2.0"_s);
        QCOMPARE(info.downloadSize, u"105.2 MB"_s);
        QVERIFY(info.isInstalled);
        QCOMPARE(info.installedVersion, u"132.0"_s);
    }

    void testSaysWhenItIsntInstalled()
    {
        writeFile(fake(u"fail-flatpak-info"_s));

        const auto job = runJob();
        QCOMPARE(job->error(), 0);
        QVERIFY(!job->info().isInstalled);
    }

    void testFailsWhenRemoteInfoDoes()
    {
        writeFile(fake(u"fail-flatpak-remote-info"_s));

        QCOMPARE(runJob()->errorText(), u"Flatpak couldn't say what org.mozilla.firefox is."_s);
    }
};

QTEST_GUILESS_MAIN(InfoTest)
#include "infotest.moc"
