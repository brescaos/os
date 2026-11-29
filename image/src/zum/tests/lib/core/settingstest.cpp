// Which sources are enabled: every one unless the settings say no, written
// with their folder, readable by everyone.
#include "../../../lib/core/settings.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class SettingsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void testEnablesEverySourceWithoutSettings()
    {
        QTemporaryDir root;
        const QString path = root.filePath(u"zum/zum.conf"_s);
        QVERIFY(Settings::isSourceEnabled(u"flatpak"_s, path));
        QVERIFY(Settings::isSourceEnabled(u"brew"_s, path));
    }

    void testWritesWhatsEnabledWithItsFolderReadableByEveryone()
    {
        QTemporaryDir root;
        const QString path = root.filePath(u"zum/zum.conf"_s);
        QVERIFY(Settings::setSourceEnabled(u"flatpak"_s, false, path));
        QVERIFY(!Settings::isSourceEnabled(u"flatpak"_s, path));
        QVERIFY(Settings::isSourceEnabled(u"brew"_s, path));
        QCOMPARE(QFile::permissions(path) & ~(QFile::ReadUser | QFile::WriteUser),
                 QFile::ReadOwner | QFile::WriteOwner | QFile::ReadGroup | QFile::ReadOther);

        QVERIFY(Settings::setSourceEnabled(u"flatpak"_s, true, path));
        QVERIFY(Settings::isSourceEnabled(u"flatpak"_s, path));
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), QByteArray("[Sources]\nflatpak=true\n"));
    }
};

QTEST_GUILESS_MAIN(SettingsTest)
#include "settingstest.moc"
