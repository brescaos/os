// Runs qml/tst_*.qml with the build's com.brescaos.autotile, on a temporary
// kwinrc (AutotileLayout reads it).
#include <QQmlEngine>
#include <QStandardPaths>
#include <QtQuickTest>

class Setup : public QObject
{
    Q_OBJECT

public Q_SLOTS:
    void applicationAvailable()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void qmlEngineAvailable(QQmlEngine *engine)
    {
        engine->addImportPath(QStringLiteral(QML_IMPORT_DIR));
    }
};

QUICK_TEST_MAIN_WITH_SETUP(qmltest, Setup)

#include "qmltest.moc"
