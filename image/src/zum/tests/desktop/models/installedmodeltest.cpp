// The Installed page's model: its jobs run while the event loop does, then
// what they found is one list by name, whatever the source, filtered by text
// and kind; a source that fails says why, and the others' packages show.
#include "../../../desktop/models/installedmodel.h"

#include <QSignalSpy>
#include <QTest>
#include <QTimer>

using namespace Qt::StringLiterals;

namespace
{

// Finishes on the event loop, after delay, with packages, or with errorText.
class FakeListInstalledJob : public ListInstalledJob
{
public:
    explicit FakeListInstalledJob(const QList<SearchResult> &packages, int delay, const QString &errorText = {})
        : ListInstalledJob(nullptr)
        , m_packages(packages)
        , m_delay(delay)
        , m_errorText(errorText)
    {
    }

    void start() override
    {
        QTimer::singleShot(m_delay, this, [this] {
            if (m_errorText.isEmpty()) {
                succeed();
            } else {
                fail(m_errorText);
            }
        });
    }

    QList<SearchResult> packages() const override
    {
        return m_packages;
    }

private:
    const QList<SearchResult> m_packages;
    const int m_delay;
    const QString m_errorText;
};

SearchResult package(const QString &source, const QString &id, const QString &name)
{
    return {.source = source, .id = id, .name = name, .version = u"1.0"_s, .description = {}, .shortId = {}};
}

const QList<SearchResult> flatpakApps{package(u"flatpak"_s, u"org.kde.kate"_s, u"Kate"_s),
                                      package(u"flatpak"_s, u"org.mozilla.firefox"_s, u"Firefox"_s)};
const QList<SearchResult> brewFormulae{package(u"brew"_s, u"git"_s, u"git"_s), package(u"brew"_s, u"htop"_s, u"htop"_s)};

QStringList names(const InstalledModel &model)
{
    QStringList names;
    for (int row = 0; row < model.rowCount(); ++row) {
        names << model.index(row).data(InstalledModel::NameRole).toString();
    }
    return names;
}

}

class InstalledModelTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void testShowsEverySourcesPackagesByName()
    {
        InstalledModel model;
        model.load({new FakeListInstalledJob(flatpakApps, 50), new FakeListInstalledJob(brewFormulae, 100)});
        QVERIFY(model.isLoading());
        QCOMPARE(model.rowCount(), 0);

        QTRY_VERIFY(!model.isLoading());
        QCOMPARE(model.errorTexts(), QStringList());
        QCOMPARE(names(model), QStringList({u"Firefox"_s, u"git"_s, u"htop"_s, u"Kate"_s}));
        const QModelIndex kate = model.index(3);
        QCOMPARE(kate.data(InstalledModel::SourceRole).toString(), u"flatpak"_s);
        QCOMPARE(kate.data(InstalledModel::PackageIdRole).toString(), u"org.kde.kate"_s);
        QCOMPARE(kate.data(InstalledModel::VersionRole).toString(), u"1.0"_s);
        // A Flatpak app's icon is its id, in the theme; a formula has none.
        QCOMPARE(kate.data(InstalledModel::IconSourceRole).toString(), u"org.kde.kate"_s);
        QCOMPARE(model.index(1).data(InstalledModel::IconSourceRole).toString(), QString());
    }

    void testFiltersByTextAndKind()
    {
        InstalledModel model;
        model.load({new FakeListInstalledJob(flatpakApps, 0), new FakeListInstalledJob(brewFormulae, 0)});
        QTRY_VERIFY(!model.isLoading());

        model.setKind(InstalledModel::Apps);
        QCOMPARE(names(model), QStringList({u"Firefox"_s, u"Kate"_s}));
        model.setKind(InstalledModel::Tools);
        QCOMPARE(names(model), QStringList({u"git"_s, u"htop"_s}));
        model.setKind(InstalledModel::AllKinds);
        // By name or id, without case.
        model.setFilterText(u"MOZILLA"_s);
        QCOMPARE(names(model), QStringList({u"Firefox"_s}));
        model.setFilterText(u"t"_s);
        QCOMPARE(names(model), QStringList({u"git"_s, u"htop"_s, u"Kate"_s}));
        model.setFilterText({});
        QCOMPARE(model.rowCount(), 4);
    }

    void testShowsAFailedSourcesErrorAndTheOthersPackages()
    {
        InstalledModel model;
        QSignalSpy errors(&model, &InstalledModel::errorTextsChanged);
        model.load({new FakeListInstalledJob(flatpakApps, 0), new FakeListInstalledJob({}, 0, u"Homebrew couldn't list what it has installed."_s)});

        QVERIFY(errors.wait());
        QTRY_VERIFY(!model.isLoading());
        QCOMPARE(model.errorTexts(), QStringList({u"Homebrew couldn't list what it has installed."_s}));
        QCOMPARE(names(model), QStringList({u"Firefox"_s, u"Kate"_s}));
    }
};

QTEST_GUILESS_MAIN(InstalledModelTest)
#include "installedmodeltest.moc"
