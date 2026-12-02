// Finding out about an app: flatpak remote-info, then flatpak info, as the
// user, with a fake of flatpak, then its website, from an AppStream catalog
// of the test's.
#include "../../../../../lib/sources/flatpak/jobs/infojob.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QSysInfo>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace Qt::StringLiterals;

class InfoJobTest : public QObject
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
        m_paths.appstreamFolder = fake(u"appstream"_s);
        writeFile(fake(u"flatpak-remote-info.out"_s), "\nFirefox - Fast, Private & Safe Web Browser\n\n"
                                                      "        ID: org.mozilla.firefox\n"
                                                      "   Version: 133.0\n"
                                                      "   License: MPL-2.0\n"
                                                      "  Download: 105.2 MB\n"
                                                      " Installed: 250.1 MB\n"
                                                      "   Runtime: org.freedesktop.Platform/aarch64/25.08\n"
                                                      "    Commit: 2222\n");
    }

    void testTellsWhatTheAppIsAndWhetherItsInstalled()
    {
        writeFile(fake(u"flatpak-info.out"_s), "   Version: 132.0\n    Commit: 1111\n");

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
        QCOMPARE(info.dependencies, QStringList{u"org.freedesktop.Platform 25.08"_s});
        QVERIFY(info.isInstalled);
        QCOMPARE(info.installedVersion, u"132.0"_s);
        // Its commit isn't the remote's.
        QCOMPARE(info.isUpdateAvailable, std::optional<bool>(true));
        // Without a catalog, no website: no error either.
        QCOMPARE(info.homepage, QString());
    }

    void testFindsItsWebsiteInTheCatalog_data()
    {
        QTest::addColumn<QString>("id");
        QTest::newRow("its id") << u"org.mozilla.firefox"_s;
        QTest::newRow("its id with .desktop") << u"org.mozilla.firefox.desktop"_s;
    }

    void testFindsItsWebsiteInTheCatalog()
    {
        QFETCH(QString, id);
        const QString folder = fake(u"appstream/flathub/%1/active"_s.arg(QSysInfo::currentCpuArchitecture() == u"arm64"_s
                                                                             ? u"aarch64"_s
                                                                             : QSysInfo::currentCpuArchitecture()));
        QVERIFY(QDir().mkpath(folder));
        writeFile(folder + u"/appstream.xml"_s, (u"<?xml version=\"1.0\"?>\n<components origin=\"flathub\">\n"
                                                 "  <component type=\"desktop-application\">\n"
                                                 "    <id>org.kde.kate</id>\n"
                                                 "    <url type=\"homepage\">https://kate-editor.org/</url>\n"
                                                 "  </component>\n"
                                                 "  <component type=\"desktop-application\">\n"
                                                 "    <id>"_s + id + u"</id>\n"
                                                 "    <provides><id>org.mozilla.Firefox</id></provides>\n"
                                                 "    <url type=\"bugtracker\">https://bugzilla.mozilla.org/</url>\n"
                                                 "    <url type=\"homepage\">https://www.mozilla.org/firefox/</url>\n"
                                                 "  </component>\n"
                                                 "</components>\n"_s).toUtf8());

        QCOMPARE(runJob()->info().homepage, u"https://www.mozilla.org/firefox/"_s);
    }

    void testFindsItsDescriptionInTheCatalog()
    {
        const QString folder = fake(u"appstream/flathub/%1/active"_s.arg(QSysInfo::currentCpuArchitecture() == u"arm64"_s
                                                                             ? u"aarch64"_s
                                                                             : QSysInfo::currentCpuArchitecture()));
        QVERIFY(QDir().mkpath(folder));
        writeFile(folder + u"/appstream.xml"_s, "<?xml version=\"1.0\"?>\n<components origin=\"flathub\">\n"
                                                 "  <component type=\"desktop-application\">\n"
                                                 "    <id>org.mozilla.firefox</id>\n"
                                                 "    <description>\n"
                                                 "      <p>Firefox is a <em>fast</em>,\n        private browser.</p>\n"
                                                 "      <p xml:lang=\"es\">Firefox es un navegador.</p>\n"
                                                 "      <ul>\n"
                                                 "        <li>Tabs</li>\n"
                                                 "        <li xml:lang=\"es\">Pestañas</li>\n"
                                                 "        <li>Sync</li>\n"
                                                 "      </ul>\n"
                                                 "      <p>Made by Mozilla.</p>\n"
                                                 "    </description>\n"
                                                 "    <description xml:lang=\"ca\"><p>Un navegador.</p></description>\n"
                                                 "  </component>\n"
                                                 "</components>\n");

        // Plain text, untranslated: paragraphs apart, a list's items a line each.
        QCOMPARE(runJob()->info().fullDescription,
                 u"Firefox is a fast, private browser.\n\n• Tabs\n• Sync\n\nMade by Mozilla."_s);
    }

    void testFindsItsScreenshotsInTheCatalog()
    {
        const QString folder = fake(u"appstream/flathub/%1/active"_s.arg(QSysInfo::currentCpuArchitecture() == u"arm64"_s
                                                                             ? u"aarch64"_s
                                                                             : QSysInfo::currentCpuArchitecture()));
        QVERIFY(QDir().mkpath(folder));
        writeFile(folder + u"/appstream.xml"_s, "<?xml version=\"1.0\"?>\n<components origin=\"flathub\">\n"
                                                 "  <component type=\"desktop-application\">\n"
                                                 "    <id>org.mozilla.firefox</id>\n"
                                                 "    <screenshots>\n"
                                                 "      <screenshot type=\"default\">\n"
                                                 "        <caption>The browser</caption>\n"
                                                 "        <image type=\"source\">https://dl.flathub.org/media/1/source.png</image>\n"
                                                 "        <image type=\"thumbnail\" width=\"1248\" height=\"702\">https://dl.flathub.org/media/1/1248.png</image>\n"
                                                 "        <image type=\"thumbnail\" width=\"624\" height=\"351\">https://dl.flathub.org/media/1/624.png</image>\n"
                                                 "        <image type=\"thumbnail\" width=\"224\" height=\"126\">https://dl.flathub.org/media/1/224.png</image>\n"
                                                 "      </screenshot>\n"
                                                 "      <screenshot>\n"
                                                 "        <image>https://dl.flathub.org/media/2/source.png</image>\n"
                                                 "        <image type=\"thumbnail\" width=\"224\" height=\"126\">https://dl.flathub.org/media/2/224.png</image>\n"
                                                 "      </screenshot>\n"
                                                 "      <screenshot>\n"
                                                 "        <video>https://dl.flathub.org/media/3/video.webm</video>\n"
                                                 "      </screenshot>\n"
                                                 "    </screenshots>\n"
                                                 "  </component>\n"
                                                 "</components>\n");

        // Each one's smallest thumbnail at least 624 pixels wide, else its
        // original; a video's, none.
        QCOMPARE(runJob()->info().screenshots,
                 QStringList({u"https://dl.flathub.org/media/1/624.png"_s, u"https://dl.flathub.org/media/2/source.png"_s}));
    }

    void testSaysWhenItsUpToDate()
    {
        writeFile(fake(u"flatpak-info.out"_s), "   Version: 133.0\n    Commit: 2222\n");

        QCOMPARE(runJob()->info().isUpdateAvailable, std::optional<bool>(false));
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

QTEST_GUILESS_MAIN(InfoJobTest)
#include "infojobtest.moc"
