// How zum search shows its results: a table, cleaned, cut to the terminal.
#include "../../../cli/output/packagetable.h"

#include <QTest>

using namespace Qt::StringLiterals;

class PackageTableTest : public QObject
{
    Q_OBJECT

private:
    const QList<Package> m_packages{
        {.source = u"flatpak"_s, .id = u"org.gimp.GIMP"_s, .name = u"GIMP"_s, .version = u"3.0.2"_s,
         .description = u"Create images and edit photographs"_s},
        {.source = u"brew"_s, .id = u"gimp-tools"_s, .name = u"gimp-tools"_s, .version = u"1.0"_s,
         .description = u"\x1b]52;c;ZXZpbA==\x07Helpers\tfor GIMP"_s},
    };

private Q_SLOTS:
    void init()
    {
        qputenv("LANGUAGE", "en");
    }

    void testAlignsTheColumnsAndCleansTheFields()
    {
        QCOMPARE(formatPackageTable(m_packages, false, 20),
                 u"Name        Id             Version  Source   Description\n"
                 "GIMP        org.gimp.GIMP  3.0.2    flatpak  Create images and edit photographs\n"
                 "gimp-tools  gimp-tools     1.0      brew     Helpers for GIMP\n"_s);
    }

    void testCutsTheDescriptionOnATerminal()
    {
        QCOMPARE(formatPackageTable(m_packages, true, 66),
                 u"\x1b[1mName        Id             Version  Source   Description\x1b[0m\n"
                 "GIMP        org.gimp.GIMP  3.0.2    flatpak  Create images and...\n"
                 "gimp-tools  gimp-tools     1.0      brew     Helpers for GIMP\n"_s);
    }
};

QTEST_GUILESS_MAIN(PackageTableTest)
#include "packagetabletest.moc"
