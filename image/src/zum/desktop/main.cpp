// zum-desktop, zum's app: the window to find, install and update apps and
// terminal tools (README.md).
#include <KLocalizedQmlContext>
#include <KLocalizedString>

#include <QApplication>
#include <QCommandLineParser>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QtQml/qqmlextensionplugin.h>

#include <cstdio>
#include <unistd.h>

using namespace Qt::StringLiterals;

// The QML module is a static library, shared with the tests.
Q_IMPORT_QML_PLUGIN(com_brescaos_zumPlugin)

int main(int argc, char *argv[])
{
    KLocalizedString::setApplicationDomain(TRANSLATION_DOMAIN);
    // Checked before QApplication loads any GUI plugin or theme as root.
    if (geteuid() == 0) {
        std::fprintf(stderr, "zum-desktop: %s\n", qPrintable(i18n("run it as your user, not as root.")));
        return 1;
    }

    // QApplication, not QGuiApplication: Plasma's platform theme then gives the
    // window the user's colour scheme and follows it when it changes.
    QApplication app(argc, argv);
    QApplication::setApplicationVersion(QStringLiteral(ZUM_VERSION));
    // Also the window's icon: KWin takes it from the .desktop file.
    QApplication::setDesktopFileName(u"com.brescaos.zum"_s);

    QCommandLineParser parser;
    parser.setApplicationDescription(i18n("Find, install and update apps and terminal tools."));
    parser.addHelpOption();
    parser.addVersionOption();
    parser.process(app);

    if (QQuickStyle::name().isEmpty()) {
        QQuickStyle::setStyle(u"org.kde.desktop"_s);
    }

    QQmlApplicationEngine engine;
    KLocalization::setupLocalizedContext(&engine);
    engine.loadFromModule("com.brescaos.zum", "Main");
    if (engine.rootObjects().isEmpty()) {
        return 1;
    }

    return app.exec();
}
