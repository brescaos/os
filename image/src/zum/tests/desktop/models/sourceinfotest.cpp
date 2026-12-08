// What QML knows of each source by its id, and of an unknown one.
#include "../../../desktop/models/sourceinfo.h"

#include <QTest>

using namespace Qt::StringLiterals;

class SourceInfoTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void testNamesEachSource()
    {
        const SourceInfo info;
        QCOMPARE(info.name(u"brew"_s), u"Homebrew"_s);
        QCOMPARE(info.name(u"flatpak"_s), u"Flatpak"_s);
        QCOMPARE(info.name(QString()), QString());
    }

    void testSaysWhichInstallTerminalTools()
    {
        const SourceInfo info;
        QVERIFY(info.isTerminalTool(u"brew"_s));
        QVERIFY(!info.isTerminalTool(u"flatpak"_s));
        QVERIFY(!info.isTerminalTool(u"nonexistent"_s));
    }
};

QTEST_GUILESS_MAIN(SourceInfoTest)
#include "sourceinfotest.moc"
