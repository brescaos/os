// Every source zum knows, found by its id, and the jobs each makes: its own.
#include "../../../lib/sources/brew/jobs/infojob.h"
#include "../../../lib/sources/brew/jobs/installformulajob.h"
#include "../../../lib/sources/brew/jobs/listfeaturedjob.h"
#include "../../../lib/sources/brew/jobs/listinstalledjob.h"
#include "../../../lib/sources/brew/jobs/searchjob.h"
#include "../../../lib/sources/brew/jobs/uninstallformulajob.h"
#include "../../../lib/sources/brew/jobs/updatejob.h"
#include "../../../lib/sources/flatpak/jobs/infojob.h"
#include "../../../lib/sources/flatpak/jobs/installjob.h"
#include "../../../lib/sources/flatpak/jobs/listfeaturedjob.h"
#include "../../../lib/sources/flatpak/jobs/listinstalledjob.h"
#include "../../../lib/sources/flatpak/jobs/searchjob.h"
#include "../../../lib/sources/flatpak/jobs/uninstalljob.h"
#include "../../../lib/sources/flatpak/jobs/updatejob.h"
#include "../../../lib/sources/sources.h"

#include <QTest>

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
        QCOMPARE(brew->themeIconName(git), QString());
        const Package kate{.source = u"flatpak"_s, .id = u"org.kde.kate"_s, .name = u"Kate"_s, .version = {}, .description = {},
                           .shortId = u"kate"_s};
        QCOMPARE(flatpak->themeIconName(kate), u"org.kde.kate"_s);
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
