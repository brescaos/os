// System Settings > Window Management > Automatic Tiling as System Settings
// loads it: the plugin, its metadata and its page (src/kcm/ui/main.qml),
// driven on a temporary kwinrc.
#include <KAbstractConfigModule>
#include <KConfig>
#include <KConfigGroup>
#include <KPluginMetaData>
#include <KQuickConfigModule>
#include <KQuickConfigModuleLoader>
#include <KSharedConfig>

#include <QFile>
#include <QJSValue>
#include <QQmlEngine>
#include <QQuickItem>
#include <QStandardPaths>
#include <QTest>

#include <memory>

using namespace Qt::StringLiterals;

class KcmTest : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<KQuickConfigModule> m_module;
    QQuickItem *m_page = nullptr;

    QString path() const
    {
        return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + u"/kwinrc"_s;
    }

    // As another program does: its own KConfig, in the file.
    void write(const char *group, const char *key, const QString &value)
    {
        KConfig config(path(), KConfig::SimpleConfig);
        config.group(QString::fromLatin1(group)).writeEntry(key, value);
        config.sync();
    }

    QString saved(const char *group, const char *key) const
    {
        const KConfig config(path(), KConfig::SimpleConfig);
        return config.group(QString::fromLatin1(group)).readEntry(key, QString());
    }

    QQuickItem *control(const char *objectName) const
    {
        return m_page->findChild<QQuickItem *>(QString::fromLatin1(objectName));
    }

    QVariant pending(const char *name) const
    {
        return m_page->property(name);
    }

    void writeEverythingNonDefault()
    {
        write("Plugins", "com.brescaos.autotileEnabled", u"true"_s);
        write("Script-com.brescaos.autotile", "Layout", u"grid"_s);
        write("Script-com.brescaos.autotile", "Gap", u"12"_s);
        write("Script-com.brescaos.autotile", "ShowInTray", u"true"_s);
    }

    // The module as System Settings loads it, with kwinrc as it is now.
    [[nodiscard]] bool loadModule()
    {
        auto engine = std::make_shared<QQmlEngine>();
        engine->addImportPath(QStringLiteral(QML_IMPORT_DIR));
        auto result = KQuickConfigModuleLoader::loadModule(KPluginMetaData(QStringLiteral(KCM_PLUGIN_FILE)), nullptr, {}, engine);
        if (!result) {
            qWarning() << result.errorText;
            return false;
        }
        m_module.reset(result.plugin);
        m_page = m_module->mainUi();
        if (!m_page) {
            qWarning() << m_module->errorString();
            return false;
        }
        m_module->load();
        return true;
    }

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void init()
    {
        QFile::remove(path());
        KSharedConfig::openConfig(u"kwinrc"_s)->reparseConfiguration();
    }

    void cleanup()
    {
        m_module.reset();
        m_page = nullptr;
        QFile::remove(path());
    }

    void loadsWithItsMetadataAndButtons()
    {
        const KPluginMetaData metaData(QStringLiteral(KCM_PLUGIN_FILE));
        QVERIFY(metaData.isValid());
        QCOMPARE(metaData.pluginId(), u"kcm_brescaos_autotile"_s);
        QCOMPARE(metaData.name(), u"Automatic Tiling"_s);
        QVERIFY(loadModule());
        QCOMPARE(m_module->buttons(), KAbstractConfigModule::Apply | KAbstractConfigModule::Default);
    }

    void startsAtTheDefaultsWithNothingSaved()
    {
        QVERIFY(loadModule());
        QCOMPARE(pending("pendingEnabled"), false);
        QCOMPARE(pending("pendingLayout"), u"binaryTree"_s);
        QCOMPARE(pending("pendingGap"), 8);
        QCOMPARE(pending("pendingShowInTray"), false);
        QVERIFY(m_module->representsDefaults());
        QVERIFY(!m_module->needsSave());
        QVERIFY(!control("layoutList")->isVisible());
        QVERIFY(!control("gapSpinBox")->isVisible());
    }

    void startsFromWhatsSaved()
    {
        writeEverythingNonDefault();
        QVERIFY(loadModule());
        QCOMPARE(pending("pendingEnabled"), true);
        QCOMPARE(pending("pendingLayout"), u"grid"_s);
        QCOMPARE(pending("pendingGap"), 12);
        QCOMPARE(pending("pendingShowInTray"), true);
        QVERIFY(!m_module->representsDefaults());
        QVERIFY(!m_module->needsSave());
        QVERIFY(control("layoutList")->isVisible());
        QVERIFY(control("gapSpinBox")->isVisible());
    }

    void theControlsChangeOnlyWhatsPending()
    {
        QVERIFY(loadModule());
        QMetaObject::invokeMethod(control("enabledSwitch"), "click");
        QCOMPARE(pending("pendingEnabled"), true);
        QVERIFY(m_module->needsSave());
        QVERIFY(control("layoutList")->isVisible());

        QMetaObject::invokeMethod(control("layoutList"), "picked", Q_ARG(QString, u"grid"_s));
        QCOMPARE(pending("pendingLayout"), u"grid"_s);

        control("gapSpinBox")->setProperty("value", 20);
        QMetaObject::invokeMethod(control("gapSpinBox"), "valueModified");
        QCOMPARE(pending("pendingGap"), 20);

        QMetaObject::invokeMethod(control("trayCheckBox"), "click");
        QCOMPARE(pending("pendingShowInTray"), true);

        QVERIFY(!QFile::exists(path()));
    }

    void applySavesWhatsPending()
    {
        QVERIFY(loadModule());
        m_page->setProperty("pendingEnabled", true);
        m_page->setProperty("pendingLayout", u"grid"_s);
        m_page->setProperty("pendingGap", 20);
        m_page->setProperty("pendingShowInTray", true);
        m_module->save();
        QCOMPARE(saved("Plugins", "com.brescaos.autotileEnabled"), u"true"_s);
        QCOMPARE(saved("Script-com.brescaos.autotile", "Layout"), u"grid"_s);
        QCOMPARE(saved("Script-com.brescaos.autotile", "Gap"), u"20"_s);
        QCOMPARE(saved("Script-com.brescaos.autotile", "ShowInTray"), u"true"_s);
        QVERIFY(!m_module->needsSave());
    }

    void loadDiscardsWhatsPending()
    {
        QVERIFY(loadModule());
        m_page->setProperty("pendingEnabled", true);
        QVERIFY(m_module->needsSave());
        m_module->load();
        QCOMPARE(pending("pendingEnabled"), false);
        QVERIFY(!m_module->needsSave());
    }

    void defaultsChangeWhatsPendingNotWhatsSaved()
    {
        writeEverythingNonDefault();
        QVERIFY(loadModule());
        m_module->defaults();
        QCOMPARE(pending("pendingEnabled"), false);
        QCOMPARE(pending("pendingLayout"), u"binaryTree"_s);
        QCOMPARE(pending("pendingGap"), 8);
        QCOMPARE(pending("pendingShowInTray"), false);
        QVERIFY(m_module->representsDefaults());
        QVERIFY(m_module->needsSave());
        QCOMPARE(saved("Script-com.brescaos.autotile", "Layout"), u"grid"_s);
    }

    void followsWhatsSavedElsewhere()
    {
        QVERIFY(loadModule());
        write("Script-com.brescaos.autotile", "Layout", u"master"_s);
        QTRY_COMPARE(pending("pendingLayout").toString(), u"master"_s);
        QVERIFY(!m_module->needsSave());
    }

    void theGapShowsItsUnit()
    {
        QVERIFY(loadModule());
        QQuickItem *spinBox = control("gapSpinBox");
        auto textFromValue = spinBox->property("textFromValue").value<QJSValue>();
        QCOMPARE(textFromValue.call({12}).toString(), u"12 px"_s);
        auto valueFromText = spinBox->property("valueFromText").value<QJSValue>();
        QCOMPARE(valueFromText.call({u"20 px"_s}).toInt(), 20);
        QCOMPARE(valueFromText.call({u"abc"_s}).toInt(), 0);
    }
};

QTEST_MAIN(KcmTest)

#include "kcmtest.moc"
