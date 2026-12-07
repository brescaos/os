// Which package a name is, among those found: one, none or several.
#include "../../../cli/commands/info.h"
#include "../../../cli/core/error.h"

#include <QTest>

using namespace Qt::StringLiterals;

class InfoTest : public QObject
{
    Q_OBJECT

private:
    const QList<Package> m_packages{
        {.source = u"brew"_s, .id = u"node"_s, .name = u"node"_s, .version = {}, .description = {}, .shortId = {}},
        {.source = u"flatpak"_s,
         .id = u"org.kde.kate"_s,
         .name = u"Kate"_s,
         .version = {},
         .description = {},
         .shortId = u"kate"_s},
        {.source = u"brew"_s, .id = u"kate"_s, .name = u"kate"_s, .version = {}, .description = {}, .shortId = {}},
    };

private Q_SLOTS:
    void testChoosesTheOneCalledSo()
    {
        QCOMPARE(choosePackage(u"NODE"_s, u"zum info"_s, m_packages, u"none"_s).id, u"node"_s);
    }

    void testFailsWithNone()
    {
        try {
            choosePackage(u"gimp"_s, u"zum info"_s, m_packages, u"nothing is called gimp"_s);
            QFAIL("a package was chosen");
        } catch (const ZumError &error) {
            QCOMPARE(error.message, u"nothing is called gimp"_s);
            QCOMPARE(error.exitStatus, 1);
        }
    }

    // It lists them and says so itself: the error carries that sentence,
    // already shown.
    void testFailsWithSeveral()
    {
        try {
            choosePackage(u"kate"_s, u"zum info"_s, m_packages, u"none"_s);
            QFAIL("a package was chosen");
        } catch (const ZumError &error) {
            QCOMPARE(error.message,
                     u"Several are called \"kate\": run zum info with one of their ids, or with --brew or --flatpak."_s);
            QVERIFY(error.isAlreadyShown);
            QCOMPARE(error.exitStatus, 1);
        }
    }
};

QTEST_GUILESS_MAIN(InfoTest)
#include "infotest.moc"
