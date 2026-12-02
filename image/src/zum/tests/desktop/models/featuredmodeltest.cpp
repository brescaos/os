// The Explore page's model: its job runs while the event loop does, then its
// packages are its rows, or its error is the model's.
#include "../../../desktop/models/featuredmodel.h"

#include <QSignalSpy>
#include <QTest>
#include <QTimer>
#include <QUrl>

using namespace Qt::StringLiterals;

namespace
{

// Finishes on the event loop with packages, or with errorText.
class FakeListFeaturedJob : public ListFeaturedJob
{
public:
    explicit FakeListFeaturedJob(const QList<FeaturedPackage> &packages, const QString &errorText = {})
        : ListFeaturedJob({}, nullptr)
        , m_packages(packages)
        , m_errorText(errorText)
    {
    }

    void start() override
    {
        QTimer::singleShot(50, this, [this] {
            if (m_errorText.isEmpty()) {
                succeed();
            } else {
                fail(m_errorText);
            }
        });
    }

    QList<FeaturedPackage> packages() const override
    {
        return m_packages;
    }

private:
    const QList<FeaturedPackage> m_packages;
    const QString m_errorText;
};

}

class FeaturedModelTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void testShowsThePackagesOnceTheJobFinishes()
    {
        const SearchResult kate{.source = u"flatpak"_s, .id = u"org.kde.kate"_s, .name = u"Kate"_s,
                                .version = u"25.08.3"_s, .description = u"Advanced text editor"_s, .shortId = u"kate"_s};
        const SearchResult git{.source = u"brew"_s, .id = u"git"_s, .name = u"git"_s, .version = {}, .description = {}, .shortId = {}};
        FeaturedModel model;
        QSignalSpy loading(&model, &FeaturedModel::isLoadingChanged);
        model.load(new FakeListFeaturedJob({{.package = kate, .iconPath = u"/icons/kate.png"_s, .isInstalled = true},
                                            {.package = git, .iconPath = {}, .isInstalled = false}}));
        QVERIFY(model.isLoading());
        QCOMPARE(model.rowCount(), 0);

        QVERIFY(loading.wait());
        QVERIFY(!model.isLoading());
        QCOMPARE(model.errorText(), QString());
        QCOMPARE(model.rowCount(), 2);
        const QModelIndex first = model.index(0);
        QCOMPARE(first.data(FeaturedModel::PackageIdRole).toString(), u"org.kde.kate"_s);
        QCOMPARE(first.data(FeaturedModel::NameRole).toString(), u"Kate"_s);
        QCOMPARE(first.data(FeaturedModel::DescriptionRole).toString(), u"Advanced text editor"_s);
        QCOMPARE(first.data(FeaturedModel::IconSourceRole).toUrl(), QUrl(u"file:///icons/kate.png"_s));
        QVERIFY(first.data(FeaturedModel::IsInstalledRole).toBool());
        // No icon: an empty URL, for the card's tile.
        QVERIFY(model.index(1).data(FeaturedModel::IconSourceRole).toUrl().isEmpty());
    }

    void testShowsTheJobsError()
    {
        FeaturedModel model;
        QSignalSpy error(&model, &FeaturedModel::errorTextChanged);
        model.load(new FakeListFeaturedJob({}, u"Flatpak couldn't list what it has installed."_s));

        QVERIFY(error.wait());
        QCOMPARE(model.errorText(), u"Flatpak couldn't list what it has installed."_s);
        QCOMPARE(model.rowCount(), 0);
        QTRY_VERIFY(!model.isLoading());
    }
};

QTEST_GUILESS_MAIN(FeaturedModelTest)
#include "featuredmodeltest.moc"
