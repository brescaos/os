#include "autotilelayout.h"

#include <KConfig>
#include <KConfigGroup>

#include <QDBusConnection>
#include <QFile>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>

using namespace Qt::StringLiterals;

// KWin's methods AutotileLayout calls, on the test's own session bus
// (dbus-run-session, tests/CMakeLists.txt): each call is added to calls.
class FakeKWinScripting : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.kwin.Scripting")

public:
    explicit FakeKWinScripting(QStringList &calls)
        : m_calls(calls)
    {
    }

public Q_SLOTS:
    void start()
    {
        m_calls.append(u"start"_s);
    }

private:
    QStringList &m_calls;
};

class FakeKWin : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.KWin")

public:
    explicit FakeKWin(QStringList &calls)
        : m_calls(calls)
    {
    }

public Q_SLOTS:
    void reconfigure()
    {
        m_calls.append(u"reconfigure"_s);
    }

private:
    QStringList &m_calls;
};

class AutotileLayoutTest : public QObject
{
    Q_OBJECT

private:
    QStringList m_calls;
    FakeKWinScripting m_scripting{m_calls};
    FakeKWin m_kwin{m_calls};

    QString path() const
    {
        return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + u"/kwinrc"_s;
    }

    // Nothing was called on KWin: a fence, since a call made by what came before
    // would arrive before the one setGap() makes, on the same connection.
    void verifyNothingCalledOnKWin()
    {
        AutotileLayout fence;
        fence.setGap(9);
        QTRY_COMPARE(m_calls, QStringList{u"reconfigure"_s});
    }

    // As another program does: its own KConfig, in the file.
    void write(const char *group, const char *key, const QString &value)
    {
        KConfig config(path(), KConfig::SimpleConfig);
        config.group(QString::fromLatin1(group)).writeEntry(key, value);
        config.sync();
    }

private Q_SLOTS:
    void initTestCase()
    {
        QDBusConnection bus = QDBusConnection::sessionBus();
        QVERIFY(bus.registerObject(u"/Scripting"_s, &m_scripting, QDBusConnection::ExportAllSlots));
        QVERIFY(bus.registerObject(u"/KWin"_s, &m_kwin, QDBusConnection::ExportAllSlots));
        QVERIFY(bus.registerService(u"org.kde.KWin"_s));
    }

    void init()
    {
        QStandardPaths::setTestModeEnabled(true);
        m_calls.clear();
        QFile::remove(path());
        KSharedConfig::openConfig(u"kwinrc"_s)->reparseConfiguration();
    }

    void cleanup()
    {
        QFile::remove(path());
    }

    void defaults()
    {
        const AutotileLayout autotile;
        QCOMPARE(autotile.enabled(), false);
        QCOMPARE(autotile.layout(), u"binaryTree"_s);
        QCOMPARE(autotile.gap(), 8);
        QCOMPARE(autotile.defaultGap(), 8);
        QCOMPARE(autotile.maxGap(), 64);
        QCOMPARE(autotile.showInTray(), false);
    }

    void readsTheFile()
    {
        write("Plugins", "com.brescaos.autotileEnabled", u"true"_s);
        write("Script-com.brescaos.autotile", "Layout", u"grid"_s);
        write("Script-com.brescaos.autotile", "Gap", u"20"_s);
        write("Script-com.brescaos.autotile", "ShowInTray", u"true"_s);
        const AutotileLayout autotile;
        QCOMPARE(autotile.enabled(), true);
        QCOMPARE(autotile.layout(), u"grid"_s);
        QCOMPARE(autotile.gap(), 20);
        QCOMPARE(autotile.showInTray(), true);
    }

    void followsTheFile()
    {
        AutotileLayout autotile;
        QSignalSpy enabledChanged(&autotile, &AutotileLayout::enabledChanged);
        write("Plugins", "com.brescaos.autotileEnabled", u"true"_s);
        QTRY_COMPARE(autotile.enabled(), true);
        QCOMPARE(enabledChanged.count(), 1);
    }

    void followsChangesToAnExistingFile()
    {
        write("Script-com.brescaos.autotile", "ShowInTray", u"false"_s);
        AutotileLayout autotile;
        QSignalSpy layoutChanged(&autotile, &AutotileLayout::layoutChanged);
        write("Script-com.brescaos.autotile", "Layout", u"master"_s);
        QTRY_COMPARE(autotile.layout(), u"master"_s);
        QCOMPARE(layoutChanged.count(), 1);
    }

    void showInTrayIsOffByDefaultAndSaved()
    {
        AutotileLayout autotile;
        QCOMPARE(autotile.showInTray(), false);
        QSignalSpy showInTrayChanged(&autotile, &AutotileLayout::showInTrayChanged);
        autotile.setShowInTray(true);
        QCOMPARE(autotile.showInTray(), true);
        QCOMPARE(showInTrayChanged.count(), 1);
        const KConfig config(path(), KConfig::SimpleConfig);
        QCOMPARE(config.group(u"Script-com.brescaos.autotile"_s).readEntry("ShowInTray", false), true);
        verifyNothingCalledOnKWin();
    }

    void followsShowInTrayInTheFile()
    {
        AutotileLayout autotile;
        write("Script-com.brescaos.autotile", "ShowInTray", u"true"_s);
        QTRY_COMPARE(autotile.showInTray(), true);
    }

    void gapHasADefaultAndIsSaved()
    {
        AutotileLayout autotile;
        QCOMPARE(autotile.gap(), autotile.defaultGap());
        QSignalSpy gapChanged(&autotile, &AutotileLayout::gapChanged);
        autotile.setGap(20);
        QCOMPARE(autotile.gap(), 20);
        QCOMPARE(gapChanged.count(), 1);
        const KConfig config(path(), KConfig::SimpleConfig);
        QCOMPARE(config.group(u"Script-com.brescaos.autotile"_s).readEntry("Gap", 0), 20);
        QTRY_COMPARE(m_calls, QStringList{u"reconfigure"_s});
    }

    void unknownLayoutIsTheDefault()
    {
        write("Script-com.brescaos.autotile", "Layout", u"kde"_s);
        const AutotileLayout autotile;
        QCOMPARE(autotile.layout(), u"binaryTree"_s);
    }

    void listsTheLayouts()
    {
        const AutotileLayout autotile;
        const QVariantList layouts = autotile.layouts();
        QCOMPARE(layouts.size(), 3);
        const QStringList names{u"binaryTree"_s, u"master"_s, u"grid"_s};
        const QStringList labels{u"Binary tree"_s, u"Master"_s, u"Grid"_s};
        const QStringList icons{u"layout-binary-tree-symbolic.svg"_s, u"layout-master-symbolic.svg"_s, u"layout-grid-symbolic.svg"_s};
        for (int index = 0; index < layouts.size(); ++index) {
            const QVariantMap layout = layouts.at(index).toMap();
            QCOMPARE(layout.value(u"name"_s), names.at(index));
            QCOMPARE(layout.value(u"label"_s), labels.at(index));
            QCOMPARE(layout.value(u"icon"_s), icons.at(index));
            QVERIFY(!layout.value(u"description"_s).toString().isEmpty());
        }
    }

    void setEnabledSavesInPluginsAndLoadsOrUnloadsTheScript()
    {
        AutotileLayout autotile;
        QSignalSpy enabledChanged(&autotile, &AutotileLayout::enabledChanged);
        autotile.setEnabled(true);
        QCOMPARE(autotile.enabled(), true);
        QCOMPARE(enabledChanged.count(), 1);
        const auto saved = [this] {
            const KConfig config(path(), KConfig::SimpleConfig);
            return config.group(u"Plugins"_s).readEntry("com.brescaos.autotileEnabled", false);
        };
        QCOMPARE(saved(), true);
        QTRY_COMPARE(m_calls, QStringList{u"start"_s});
        m_calls.clear();
        autotile.setEnabled(false);
        QCOMPARE(autotile.enabled(), false);
        QCOMPARE(saved(), false);
        QTRY_COMPARE(m_calls, (QStringList{u"start"_s, u"reconfigure"_s}));
    }

    void setEnabledToWhatItIsDoesNothing()
    {
        AutotileLayout autotile;
        QSignalSpy enabledChanged(&autotile, &AutotileLayout::enabledChanged);
        autotile.setEnabled(false);
        QCOMPARE(enabledChanged.count(), 0);
        QVERIFY(!QFile::exists(path()));
        verifyNothingCalledOnKWin();
    }

    void setLayoutSavesItAndHasKWinReconfigure()
    {
        AutotileLayout autotile;
        QSignalSpy layoutChanged(&autotile, &AutotileLayout::layoutChanged);
        autotile.setLayout(u"grid"_s);
        QCOMPARE(autotile.layout(), u"grid"_s);
        QCOMPARE(layoutChanged.count(), 1);
        const KConfig config(path(), KConfig::SimpleConfig);
        QCOMPARE(config.group(u"Script-com.brescaos.autotile"_s).readEntry("Layout"), u"grid"_s);
        QTRY_COMPARE(m_calls, QStringList{u"reconfigure"_s});
    }
};

QTEST_GUILESS_MAIN(AutotileLayoutTest)

#include "autotilelayouttest.moc"
