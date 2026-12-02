// Finding the featured apps: in an AppStream catalog of the test's, then
// which are installed, with a fake of flatpak.
#include "../../../../../lib/sources/flatpak/jobs/listfeaturedjob.h"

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
    Flatpak::Paths m_paths;

    QString fake(const QString &name) const
    {
        return m_root->filePath(name);
    }

    void writeFile(const QString &path, const QByteArray &content = {})
    {
        QVERIFY(QDir().mkpath(QFileInfo(path).path()));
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

    std::unique_ptr<Flatpak::ListFeaturedJob> runJob(const QStringList &ids)
    {
        auto job = std::make_unique<Flatpak::ListFeaturedJob>(ids, m_paths);
        job->setAutoDelete(false);
        QSignalSpy result(job.get(), &KJob::result);
        job->start();
        if (!result.wait(10000)) {
            qWarning("the job didn't finish");
        }
        return job;
    }

    void writeCatalog()
    {
        const QString folder = m_paths.activeAppstreamFolder();
        writeFile(folder + u"/icons/64x64/org.kde.kate.png"_s);
        writeFile(folder + u"/icons/128x128/org.kde.kate.png"_s);
        writeFile(folder + u"/appstream.xml"_s, "<?xml version=\"1.0\"?>\n<components origin=\"flathub\">\n"
                                                "  <component type=\"desktop-application\">\n"
                                                "    <id>org.kde.kate</id>\n"
                                                "    <name>Kate</name>\n"
                                                "    <name xml:lang=\"es\">Kate en español</name>\n"
                                                "    <summary>Advanced text editor</summary>\n"
                                                "    <icon type=\"stock\">org.kde.kate</icon>\n"
                                                "    <icon type=\"cached\" width=\"64\" height=\"64\">org.kde.kate.png</icon>\n"
                                                "    <icon type=\"cached\" width=\"128\" height=\"128\">org.kde.kate.png</icon>\n"
                                                "    <releases>\n"
                                                "      <release version=\"25.08.3\" timestamp=\"2\"/>\n"
                                                "      <release version=\"25.08.2\" timestamp=\"1\"/>\n"
                                                "    </releases>\n"
                                                "  </component>\n"
                                                "  <component type=\"desktop-application\">\n"
                                                "    <id>org.mozilla.firefox.desktop</id>\n"
                                                "    <name>Firefox</name>\n"
                                                "    <summary>Fast, Private &amp; Safe Web Browser</summary>\n"
                                                "    <icon type=\"cached\" width=\"128\" height=\"128\">firefox.png</icon>\n"
                                                "  </component>\n"
                                                "  <component type=\"desktop-application\">\n"
                                                "    <id>org.gimp.GIMP</id>\n"
                                                "    <name>GIMP</name>\n"
                                                "  </component>\n"
                                                "</components>\n");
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
    }

    void testFindsTheAppsInTheCatalogInTheListsOrder()
    {
        writeCatalog();
        writeFile(fake(u"flatpak-list.out"_s), "org.kde.kate\tKate\t25.08.2\tAdvanced text editor\n");

        const auto job = runJob({u"org.mozilla.firefox"_s, u"org.kde.kate"_s, u"org.example.Missing"_s});
        QCOMPARE(job->error(), 0);
        QCOMPARE(calls(), QStringList{u"flatpak[list][--system][--app][--columns=application,name,version,description]"_s});
        const QList<FeaturedPackage> apps = job->packages();
        QCOMPARE(apps.size(), 2);

        // Its id without .desktop; its icon's image isn't there.
        QCOMPARE(apps.at(0).package.id, u"org.mozilla.firefox"_s);
        QCOMPARE(apps.at(0).package.shortId, u"firefox"_s);
        QCOMPARE(apps.at(0).package.description, u"Fast, Private & Safe Web Browser"_s);
        QCOMPARE(apps.at(0).iconPath, QString());
        QVERIFY(!apps.at(0).isInstalled);

        // Untranslated, its newest release and its biggest icon.
        const FeaturedPackage &kate = apps.at(1);
        QCOMPARE(kate.package.source, u"flatpak"_s);
        QCOMPARE(kate.package.name, u"Kate"_s);
        QCOMPARE(kate.package.description, u"Advanced text editor"_s);
        QCOMPARE(kate.package.version, u"25.08.3"_s);
        QCOMPARE(kate.iconPath, m_paths.activeAppstreamFolder() + u"/icons/128x128/org.kde.kate.png"_s);
        QVERIFY(kate.isInstalled);
    }

    void testFindsNothingWithoutACatalog()
    {
        const auto job = runJob({u"org.kde.kate"_s});
        QCOMPARE(job->error(), 0);
        QVERIFY(job->packages().isEmpty());
        QCOMPARE(calls(), QStringList());
    }

    void testFailsWhenListingWhatsInstalledDoes()
    {
        writeCatalog();
        writeFile(fake(u"fail-flatpak-list"_s));

        QCOMPARE(runJob({u"org.kde.kate"_s})->errorText(), u"Flatpak couldn't list what it has installed."_s);
    }
};

QTEST_GUILESS_MAIN(ListFeaturedJobTest)
#include "listfeaturedjobtest.moc"
