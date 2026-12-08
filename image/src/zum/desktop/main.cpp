// zum-desktop, zum's app: the window to find, install and update apps and
// terminal tools (README.md).
#include <KAboutData>
#include <KLocalizedQmlContext>
#include <KLocalizedString>

#include <QApplication>
#include <QCommandLineParser>
#include <QIcon>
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

    // What Help > About Zum shows (aboutdialog.h); it also sets the
    // application's name, version and .desktop file, which gives the window
    // its icon: KWin takes it from there.
    KAboutData aboutData(u"zum-desktop"_s, i18n("Zum"), QStringLiteral(ZUM_VERSION), i18n("Software Manager"),
                         KAboutLicense::GPL_V3, u"© 2026 BrescaOS"_s);
    aboutData.setLicense(KAboutLicense::GPL_V3, KAboutLicense::OrLaterVersions);
    aboutData.setHomepage(u"https://www.brescaos.com"_s);
    aboutData.setBugAddress("https://github.com/brescaos/os/issues");
    aboutData.setDesktopFileName(u"com.brescaos.zum"_s);
    aboutData.setProgramLogo(QIcon::fromTheme(u"com.brescaos.zum"_s));
    KAboutData::setApplicationData(aboutData);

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
