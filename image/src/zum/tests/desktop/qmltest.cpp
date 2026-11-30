// zum-desktop's QML (qml/tst_*.qml), offscreen, with its QML module and i18n.
#include <KLocalizedQmlContext>

#include <QQmlEngine>
#include <QtQml/qqmlextensionplugin.h>
#include <QtQuickTest>

Q_IMPORT_QML_PLUGIN(com_brescaos_zumPlugin)

class Setup : public QObject
{
    Q_OBJECT

public Q_SLOTS:
    void qmlEngineAvailable(QQmlEngine *engine)
    {
        KLocalization::setupLocalizedContext(engine);
    }
};

QUICK_TEST_MAIN_WITH_SETUP(zum-desktop, Setup)
#include "qmltest.moc"
