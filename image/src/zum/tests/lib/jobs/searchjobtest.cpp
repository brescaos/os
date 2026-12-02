// How results rank and which are called a name, whatever their source.
#include "../../../lib/jobs/searchjob.h"

#include <QTest>

using namespace Qt::StringLiterals;

class SearchJobTest : public QObject
{
    Q_OBJECT

private:
    static SearchResult result(const QString &source, const QString &id, const QString &name)
    {
        return {.source = source, .id = id, .name = name, .version = {}, .description = {}, .shortId = {}};
    }

    static QStringList ids(const QList<SearchResult> &results)
    {
        QStringList ids;
        for (const SearchResult &result : results) {
            ids << result.source + u':' + result.id;
        }
        return ids;
    }

private Q_SLOTS:
    void testRanksTheBestFirst()
    {
        const QList<SearchResult> results{
            result(u"flatpak"_s, u"org.example.Photos"_s, u"Photos"_s),
            result(u"flatpak"_s, u"org.gimp.GIMP.Plugin.GMic"_s, u"G'MIC"_s),
            result(u"brew"_s, u"gimp-tools"_s, u"gimp-tools"_s),
            result(u"flatpak"_s, u"org.gimp.GIMP"_s, u"GIMP"_s),
            result(u"brew"_s, u"libgimp"_s, u"libgimp"_s),
        };
        // Exact without case, then starting with it, then containing it
        // (G'MIC, in its id), then the rest.
        QCOMPARE(ids(rankResults(u"gimp"_s, results)),
                 (QStringList{u"flatpak:org.gimp.GIMP"_s, u"brew:gimp-tools"_s, u"flatpak:org.gimp.GIMP.Plugin.GMic"_s,
                              u"brew:libgimp"_s, u"flatpak:org.example.Photos"_s}));
    }

    void testBreaksTiesByLengthThenNameThenOrder()
    {
        const QList<SearchResult> results{
            result(u"brew"_s, u"node-b"_s, u"node-b"_s),
            result(u"brew"_s, u"nodejs-a"_s, u"nodejs-a"_s),
            result(u"flatpak"_s, u"org.example.NodeA"_s, u"node-a"_s),
            result(u"brew"_s, u"node-a"_s, u"node-a"_s),
        };
        QCOMPARE(ids(rankResults(u"node"_s, results)),
                 (QStringList{u"flatpak:org.example.NodeA"_s, u"brew:node-a"_s, u"brew:node-b"_s, u"brew:nodejs-a"_s}));
    }

    void testFindsWhatsCalledByIdNameOrShortId()
    {
        SearchResult kate = result(u"flatpak"_s, u"org.kde.kate"_s, u"Kate"_s);
        kate.shortId = u"kate"_s;
        SearchResult gimp = result(u"flatpak"_s, u"org.gimp.GIMP"_s, u"GNU Image Manipulation Program"_s);
        gimp.shortId = u"GIMP"_s;
        const QList<SearchResult> results{
            kate,
            gimp,
            result(u"brew"_s, u"node"_s, u"node"_s),
            result(u"brew"_s, u"nodenv"_s, u"nodenv"_s),
        };
        QCOMPARE(ids(resultsCalled(u"KATE"_s, results)), QStringList{u"flatpak:org.kde.kate"_s});
        QCOMPARE(ids(resultsCalled(u"org.kde.kate"_s, results)), QStringList{u"flatpak:org.kde.kate"_s});
        QCOMPARE(ids(resultsCalled(u"gimp"_s, results)), QStringList{u"flatpak:org.gimp.GIMP"_s});
        QCOMPARE(ids(resultsCalled(u"node"_s, results)), QStringList{u"brew:node"_s});
        QCOMPARE(ids(resultsCalled(u"kde"_s, results)), QStringList{});
    }
};

QTEST_GUILESS_MAIN(SearchJobTest)
#include "searchjobtest.moc"
