// Every source zum knows, found by its id, and the jobs each makes: its own;
// a Flatpak app's icon: the remote's catalog's image, else its menu entry's,
// else its id.
#include "../../../lib/sources/brew/jobs/infojob.h"
#include "../../../lib/sources/brew/jobs/installformulajob.h"
#include "../../../lib/sources/brew/jobs/listfeaturedjob.h"
#include "../../../lib/sources/brew/jobs/listinstalledjob.h"
#include "../../../lib/sources/brew/jobs/searchjob.h"
#include "../../../lib/sources/brew/jobs/uninstallformulajob.h"
#include "../../../lib/sources/brew/jobs/updatejob.h"
#include "../../../lib/sources/flatpak/flatpaksource.h"
#include "../../../lib/sources/flatpak/jobs/infojob.h"
#include "../../../lib/sources/flatpak/jobs/installjob.h"
#include "../../../lib/sources/flatpak/jobs/listfeaturedjob.h"
#include "../../../lib/sources/flatpak/jobs/listinstalledjob.h"
#include "../../../lib/sources/flatpak/jobs/searchjob.h"
#include "../../../lib/sources/flatpak/jobs/uninstalljob.h"
#include "../../../lib/sources/flatpak/jobs/updatejob.h"
#include "../../../lib/sources/sources.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>

using namespace Qt::StringLiterals;

class SourcesTest : public QObject
{
    Q_OBJECT

private:
    // Whether each job source makes is of its type, in the order of Source's
    // create functions. They're made, not started.
    template<typename Search, typename Info, typename ListInstalled, typename ListFeatured, typename Install, typename Uninstall,
             typename Update>
    static bool makesJobs(const Source &source)
    {
        const Package package{.source = source.id(), .id = u"example"_s, .name = u"Example"_s, .version = {},
                              .description = {}, .shortId = {}};
        return dynamic_cast<Search *>(source.createSearchJob(u"example"_s).get())
            && dynamic_cast<Info *>(source.createInfoJob(package).get())
            && dynamic_cast<ListInstalled *>(source.createListInstalledJob().get())
            && dynamic_cast<ListFeatured *>(source.createListFeaturedJob({u"example"_s}).get())
            && dynamic_cast<Install *>(source.createInstallJob(package).get())
            && dynamic_cast<Uninstall *>(source.createUninstallJob(package).get())
            && dynamic_cast<Update *>(source.createUpdateJob().get());
    }

    // Writes contents to path, and the folders it's in.
    static void writeFile(const QString &path, const QByteArray &contents)
    {
        QVERIFY(QDir().mkpath(QFileInfo(path).path()));
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(contents);
    }

    // Flatpak's folders in a temporary one.
    static Flatpak::Paths flatpakPaths(const QTemporaryDir &folder)
    {
        Flatpak::Paths paths;
        paths.appstreamFolder = folder.filePath(u"appstream"_s);
        paths.exportsFolder = folder.filePath(u"exports"_s);
        return paths;
    }

    static inline const Package libreOffice{.source = u"flatpak"_s, .id = u"org.libreoffice.LibreOffice"_s, .name = u"LibreOffice"_s,
                                            .version = {}, .description = {}, .shortId = u"LibreOffice"_s};

private Q_SLOTS:
    void testListsEverySourceInOrder()
    {
        QStringList ids;
        QStringList names;
        for (const Source *source : Sources::all()) {
            ids << source->id();
            names << source->name();
        }
        QCOMPARE(ids, (QStringList{u"brew"_s, u"flatpak"_s}));
        QCOMPARE(names, (QStringList{u"Homebrew"_s, u"Flatpak"_s}));
    }

    void testFindsASourceByItsId()
    {
        QCOMPARE(Sources::find(u"flatpak"_s), Sources::all().at(1));
        QCOMPARE(Sources::find(u"nonexistent"_s), nullptr);
        QCOMPARE(Sources::find(QString()), nullptr);
    }

    void testFlatpakIsAlwaysInstalled()
    {
        QVERIFY(Sources::find(u"flatpak"_s)->isInstalled());
    }

    void testSaysWhatEachInstallsAndItsIcons()
    {
        const Source *brew = Sources::find(u"brew"_s);
        const Source *flatpak = Sources::find(u"flatpak"_s);
        QVERIFY(brew->kind() == Source::Kind::TerminalTool);
        QVERIFY(flatpak->kind() == Source::Kind::App);

        const Package git{.source = u"brew"_s, .id = u"git"_s, .name = u"git"_s, .version = {}, .description = {}, .shortId = {}};
        QCOMPARE(brew->iconSource(git), QString());
    }

    void testFlatpakIconIsTheCatalogsBiggestFirst()
    {
        const QTemporaryDir folder;
        const Flatpak::Paths paths = flatpakPaths(folder);
        const QString icons = paths.activeAppstreamFolder() + u"/icons/"_s;
        writeFile(icons + u"64x64/org.libreoffice.LibreOffice.png"_s, "png");
        writeFile(icons + u"128x128/org.libreoffice.LibreOffice.png"_s, "png");
        writeFile(paths.exportsFolder + u"/share/applications/org.libreoffice.LibreOffice.desktop"_s,
                  "[Desktop Entry]\nIcon=org.libreoffice.LibreOffice.startcenter\n");
        const FlatpakSource flatpak(paths);

        QCOMPARE(flatpak.iconSource(libreOffice), QUrl::fromLocalFile(icons + u"128x128/org.libreoffice.LibreOffice.png"_s).toString());
        QVERIFY(QFile::remove(icons + u"128x128/org.libreoffice.LibreOffice.png"_s));
        QCOMPARE(flatpak.iconSource(libreOffice), QUrl::fromLocalFile(icons + u"64x64/org.libreoffice.LibreOffice.png"_s).toString());
    }

    void testFlatpakIconIsItsMenuEntrysWithoutTheCatalogs()
    {
        const QTemporaryDir folder;
        const Flatpak::Paths paths = flatpakPaths(folder);
        writeFile(paths.exportsFolder + u"/share/applications/org.libreoffice.LibreOffice.desktop"_s,
                  "[Desktop Entry]\nName=LibreOffice\nName[es]=LibreOffice\nExec=/usr/bin/flatpak run org.libreoffice.LibreOffice %U\n"
                  "Icon=org.libreoffice.LibreOffice.startcenter\n\n[Desktop Action Writer]\nIcon=org.libreoffice.LibreOffice.writer\n");

        QCOMPARE(FlatpakSource(paths).iconSource(libreOffice), u"org.libreoffice.LibreOffice.startcenter"_s);
    }

    void testFlatpakIconIsItsIdWithoutEither()
    {
        const QTemporaryDir folder;

        QCOMPARE(FlatpakSource(flatpakPaths(folder)).iconSource(libreOffice), u"org.libreoffice.LibreOffice"_s);
    }

    void testEachSourceMakesItsOwnJobs()
    {
        QVERIFY((makesJobs<Brew::SearchJob, Brew::InfoJob, Brew::ListInstalledJob, Brew::ListFeaturedJob, Brew::InstallFormulaJob,
                           Brew::UninstallFormulaJob, Brew::UpdateJob>(*Sources::find(u"brew"_s))));
        QVERIFY((makesJobs<Flatpak::SearchJob, Flatpak::InfoJob, Flatpak::ListInstalledJob, Flatpak::ListFeaturedJob,
                           Flatpak::InstallJob, Flatpak::UninstallJob, Flatpak::UpdateJob>(*Sources::find(u"flatpak"_s))));
    }
};

QTEST_GUILESS_MAIN(SourcesTest)

#include "sourcestest.moc"
