// How zum info shows a package: a line per field, aligned, cleaned, the
// same for every source.
#include "../../../cli/output/packageinfoformat.h"

#include <QTest>

using namespace Qt::StringLiterals;

class PackageInfoFormatTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init()
    {
        qputenv("LANGUAGE", "en");
    }

    void testShowsTheFieldsItHasAlignedAndCleaned()
    {
        PackageInfo info;
        info.package = {.source = u"brew"_s, .id = u"node"_s, .name = u"node"_s, .version = u"23.3.0"_s,
                        .description = u"\x1b]0;evil\x07JavaScript runtime"_s, .shortId = {}};
        info.isInstalled = true;
        info.installedVersion = u"23.1.0"_s;
        info.license = u"MIT"_s;
        info.homepage = u"https://nodejs.org/"_s;
        info.dependencies = {u"c-ares"_s, u"icu4c@76"_s};

        QCOMPARE(formatInfo(info, false), u"Name:           node\n"
                                          "Id:             node\n"
                                          "Description:    JavaScript runtime\n"
                                          "Source:         brew\n"
                                          "Version:        23.3.0\n"
                                          "Installed:      yes (23.1.0)\n"
                                          "License:        MIT\n"
                                          "Download size:  unknown\n"
                                          "Homepage:       https://nodejs.org/\n"
                                          "Dependencies:   c-ares\n"
                                          "                icu4c@76\n"_s);
    }

    void testShowsGrayLabelsAndTheNameInBoldOnATerminal()
    {
        PackageInfo info;
        info.package = {.source = u"flatpak"_s, .id = u"org.kde.kate"_s, .name = u"Kate"_s, .version = u"25.08.3"_s,
                        .description = u"Advanced text editor"_s, .shortId = u"kate"_s};
        info.isInstalled = true;
        info.dependencies = {u"org.kde.Platform 6.11"_s};

        QCOMPARE(formatInfo(info, true), u"\x1b[90mName           \x1b[0m\x1b[1mKate\x1b[0m\n"
                                         "\x1b[90mId             \x1b[0morg.kde.kate\n"
                                         "\x1b[90mDescription    \x1b[0mAdvanced text editor\n"
                                         "\x1b[90mSource         \x1b[0mflatpak\n"
                                         "\x1b[90mVersion        \x1b[0m25.08.3\n"
                                         "\x1b[90mInstalled      \x1b[0m\x1b[32myes\x1b[0m\n"
                                         "\x1b[90mLicense        \x1b[0m\x1b[3;90munknown\x1b[0m\n"
                                         "\x1b[90mDownload size  \x1b[0m\x1b[3;90munknown\x1b[0m\n"
                                         "\x1b[90mHomepage       \x1b[0m\x1b[3;90munknown\x1b[0m\n"
                                         "\x1b[90mDependencies   \x1b[0morg.kde.Platform 6.11\n"_s);
    }

    void testSaysWhetherItsInstalledAndUpToDate_data()
    {
        QTest::addColumn<bool>("isInstalled");
        QTest::addColumn<QString>("installedVersion");
        QTest::addColumn<std::optional<bool>>("isUpdateAvailable");
        QTest::addColumn<QString>("shown");
        QTest::newRow("no") << false << QString() << std::optional<bool>() << u"no"_s;
        QTest::newRow("without a version") << true << QString() << std::optional<bool>() << u"yes"_s;
        QTest::newRow("up to date") << true << u"1.0"_s << std::optional<bool>(false) << u"yes (1.0), up to date"_s;
        QTest::newRow("an update") << true << u"1.0"_s << std::optional<bool>(true) << u"yes (1.0), update available"_s;
    }

    void testSaysWhetherItsInstalledAndUpToDate()
    {
        QFETCH(bool, isInstalled);
        QFETCH(QString, installedVersion);
        QFETCH(std::optional<bool>, isUpdateAvailable);
        QFETCH(QString, shown);
        PackageInfo info;
        info.isInstalled = isInstalled;
        info.installedVersion = installedVersion;
        info.isUpdateAvailable = isUpdateAvailable;

        QVERIFY2(formatInfo(info, false).contains(u"Installed:      "_s + shown + u'\n'), qPrintable(formatInfo(info, false)));
    }
};

QTEST_GUILESS_MAIN(PackageInfoFormatTest)
#include "packageinfoformattest.moc"
