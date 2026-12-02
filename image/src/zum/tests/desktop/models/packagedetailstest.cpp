// A package's page's details: its job runs while the event loop does, then
// what it found is theirs, or its error; a homepage only if it's the web's,
// and screenshots only if they're Flathub's.
#include "../../../desktop/models/packagedetails.h"

#include <QSignalSpy>
#include <QTest>
#include <QTimer>

using namespace Qt::StringLiterals;

namespace
{

// Finishes on the event loop with info, or with errorText.
class FakeInfoJob : public InfoJob
{
public:
    explicit FakeInfoJob(const PackageInfo &info, const QString &errorText = {})
        : InfoJob(info.package, nullptr)
        , m_info(info)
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

    PackageInfo info() const override
    {
        return m_info;
    }

private:
    const PackageInfo m_info;
    const QString m_errorText;
};

PackageInfo gitInfo(const QString &homepage)
{
    return {.package = {.source = u"brew"_s, .id = u"git"_s, .name = u"git"_s, .version = u"2.52.0"_s,
                        .description = u"Distributed revision control system"_s, .shortId = {}},
            .isInstalled = true,
            .installedVersion = u"2.51.2"_s,
            .isUpdateAvailable = true,
            .license = u"GPL-2.0-only"_s,
            .downloadSize = {},
            .homepage = homepage,
            .fullDescription = u"Git is a free and open source distributed version control system."_s,
            .dependencies = {u"gettext"_s, u"pcre2"_s}};
}

}

class PackageDetailsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void testShowsTheInfoOnceTheJobFinishes()
    {
        PackageDetails details;
        QSignalSpy loading(&details, &PackageDetails::isLoadingChanged);
        details.load(new FakeInfoJob(gitInfo(u"https://git-scm.com"_s)));
        QVERIFY(details.isLoading());
        QVERIFY(!details.isInstalled());

        QVERIFY(loading.wait());
        QVERIFY(!details.isLoading());
        QCOMPARE(details.errorText(), QString());
        QCOMPARE(details.version(), u"2.52.0"_s);
        QVERIFY(details.isInstalled());
        QCOMPARE(details.installedVersion(), u"2.51.2"_s);
        QVERIFY(details.isUpdateAvailable());
        QCOMPARE(details.license(), u"GPL-2.0-only"_s);
        QCOMPARE(details.downloadSize(), QString());
        QCOMPARE(details.homepage(), QUrl(u"https://git-scm.com"_s));
        QCOMPARE(details.dependencies(), QStringList({u"gettext"_s, u"pcre2"_s}));
        QCOMPARE(details.fullDescription(), u"Git is a free and open source distributed version control system."_s);
        QCOMPARE(details.property("description").toString(), u"Distributed revision control system"_s);
    }

    void testShowsTheJobsError()
    {
        PackageDetails details;
        QSignalSpy error(&details, &PackageDetails::errorTextChanged);
        details.load(new FakeInfoJob(gitInfo({}), u"Homebrew couldn't say what git is."_s));

        QVERIFY(error.wait());
        QCOMPARE(details.errorText(), u"Homebrew couldn't say what git is."_s);
        QVERIFY(!details.isInstalled());
        QTRY_VERIFY(!details.isLoading());
    }

    void testScreenshotsOnlyFromFlathub()
    {
        PackageInfo info = gitInfo({});
        info.screenshots = {u"https://dl.flathub.org/media/1/624.png"_s, u"http://dl.flathub.org/media/2/624.png"_s,
                            u"https://example.org/screenshot.png"_s, u"file:///etc/passwd"_s};
        PackageDetails details;
        QSignalSpy infoChanged(&details, &PackageDetails::infoChanged);
        details.load(new FakeInfoJob(info));

        QVERIFY(infoChanged.wait());
        QCOMPARE(details.screenshots(), QList<QUrl>({QUrl(u"https://dl.flathub.org/media/1/624.png"_s)}));
    }

    void testHomepageOnlyFromTheWeb_data()
    {
        QTest::addColumn<QString>("homepage");
        QTest::addColumn<QUrl>("shown");
        QTest::newRow("https") << u"https://git-scm.com"_s << QUrl(u"https://git-scm.com"_s);
        QTest::newRow("http") << u"http://example.org"_s << QUrl(u"http://example.org"_s);
        QTest::newRow("file") << u"file:///etc/passwd"_s << QUrl();
        QTest::newRow("javascript") << u"javascript:alert(1)"_s << QUrl();
        QTest::newRow("none") << QString() << QUrl();
    }

    void testHomepageOnlyFromTheWeb()
    {
        QFETCH(QString, homepage);
        QFETCH(QUrl, shown);
        PackageDetails details;
        QSignalSpy info(&details, &PackageDetails::infoChanged);
        details.load(new FakeInfoJob(gitInfo(homepage)));

        QVERIFY(info.wait());
        QCOMPARE(details.homepage(), shown);
    }
};

QTEST_GUILESS_MAIN(PackageDetailsTest)
#include "packagedetailstest.moc"
