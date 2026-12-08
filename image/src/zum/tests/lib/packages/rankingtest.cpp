// How packages rank and which are called a name, whatever their source.
#include "../../../lib/packages/ranking.h"

#include <QTest>

using namespace Qt::StringLiterals;

class RankingTest : public QObject
{
    Q_OBJECT

private:
    static Package makePackage(const QString &source, const QString &id, const QString &name)
    {
        return {.source = source, .id = id, .name = name, .version = {}, .description = {}, .shortId = {}};
    }

    static QStringList ids(const QList<Package> &packages)
    {
        QStringList ids;
        for (const Package &package : packages) {
            ids << package.source + u':' + package.id;
        }
        return ids;
    }

private Q_SLOTS:
    void testRanksTheBestFirst()
    {
        const QList<Package> packages{
            makePackage(u"flatpak"_s, u"org.example.Photos"_s, u"Photos"_s),
            makePackage(u"flatpak"_s, u"org.gimp.GIMP.Plugin.GMic"_s, u"G'MIC"_s),
            makePackage(u"brew"_s, u"gimp-tools"_s, u"gimp-tools"_s),
            makePackage(u"flatpak"_s, u"org.gimp.GIMP"_s, u"GIMP"_s),
            makePackage(u"brew"_s, u"libgimp"_s, u"libgimp"_s),
        };
        // Exact without case, then starting with it, then containing it
        // (G'MIC, in its id), then the rest.
        QCOMPARE(ids(rankPackages(u"gimp"_s, packages)),
                 (QStringList{u"flatpak:org.gimp.GIMP"_s, u"brew:gimp-tools"_s, u"flatpak:org.gimp.GIMP.Plugin.GMic"_s,
                              u"brew:libgimp"_s, u"flatpak:org.example.Photos"_s}));
    }

    void testBreaksTiesByLengthThenNameThenOrder()
    {
        const QList<Package> packages{
            makePackage(u"brew"_s, u"node-b"_s, u"node-b"_s),
            makePackage(u"brew"_s, u"nodejs-a"_s, u"nodejs-a"_s),
            makePackage(u"flatpak"_s, u"org.example.NodeA"_s, u"node-a"_s),
            makePackage(u"brew"_s, u"node-a"_s, u"node-a"_s),
        };
        QCOMPARE(ids(rankPackages(u"node"_s, packages)),
                 (QStringList{u"flatpak:org.example.NodeA"_s, u"brew:node-a"_s, u"brew:node-b"_s, u"brew:nodejs-a"_s}));
    }

    void testFindsWhatsCalledByIdNameOrShortId()
    {
        Package kate = makePackage(u"flatpak"_s, u"org.kde.kate"_s, u"Kate"_s);
        kate.shortId = u"kate"_s;
        Package gimp = makePackage(u"flatpak"_s, u"org.gimp.GIMP"_s, u"GNU Image Manipulation Program"_s);
        gimp.shortId = u"GIMP"_s;
        const QList<Package> packages{
            kate,
            gimp,
            makePackage(u"brew"_s, u"node"_s, u"node"_s),
            makePackage(u"brew"_s, u"nodenv"_s, u"nodenv"_s),
        };
        QCOMPARE(ids(packagesCalled(u"KATE"_s, packages)), QStringList{u"flatpak:org.kde.kate"_s});
        QCOMPARE(ids(packagesCalled(u"org.kde.kate"_s, packages)), QStringList{u"flatpak:org.kde.kate"_s});
        QCOMPARE(ids(packagesCalled(u"gimp"_s, packages)), QStringList{u"flatpak:org.gimp.GIMP"_s});
        QCOMPARE(ids(packagesCalled(u"node"_s, packages)), QStringList{u"brew:node"_s});
        QCOMPARE(ids(packagesCalled(u"kde"_s, packages)), QStringList{});
    }
};

QTEST_GUILESS_MAIN(RankingTest)
#include "rankingtest.moc"
