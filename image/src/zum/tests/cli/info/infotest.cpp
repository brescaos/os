// How zum info shows a package: a line per field it has, aligned, cleaned.
#include "../../../cli/info/info.h"

#include <QTest>

using namespace Qt::StringLiterals;

class InfoTest : public QObject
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

        QCOMPARE(formatInfo(info), u"Name:          node\n"
                                   "Id:            node\n"
                                   "Source:        brew\n"
                                   "Version:       23.3.0\n"
                                   "Installed:     yes (23.1.0)\n"
                                   "License:       MIT\n"
                                   "Homepage:      https://nodejs.org/\n"
                                   "Dependencies:  c-ares, icu4c@76\n"
                                   "Description:   JavaScript runtime\n"_s);
    }

    void testSaysWhetherItsInstalled_data()
    {
        QTest::addColumn<bool>("isInstalled");
        QTest::addColumn<QString>("installedVersion");
        QTest::addColumn<QString>("shown");
        QTest::newRow("no") << false << QString() << u"no"_s;
        QTest::newRow("without a version") << true << QString() << u"yes"_s;
    }

    void testSaysWhetherItsInstalled()
    {
        QFETCH(bool, isInstalled);
        QFETCH(QString, installedVersion);
        QFETCH(QString, shown);
        PackageInfo info;
        info.isInstalled = isInstalled;
        info.installedVersion = installedVersion;

        QVERIFY(formatInfo(info).contains(u"Installed:     "_s + shown + u'\n'));
    }
};

QTEST_GUILESS_MAIN(InfoTest)
#include "infotest.moc"
