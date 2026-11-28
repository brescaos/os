// zum, BrescaOS's software manager (README.md). Today only
// zum --help and zum --version.
#include <KLocalizedString>

#include <QCommandLineParser>
#include <QCoreApplication>

int main(int argc, char *argv[])
{
    // Core only: zum will run as root, so it loads no GUI, plugins or themes.
    QCoreApplication app(argc, argv);
    KLocalizedString::setApplicationDomain(TRANSLATION_DOMAIN);
    QCoreApplication::setApplicationName(QStringLiteral("zum"));
    QCoreApplication::setApplicationVersion(QStringLiteral(ZUM_VERSION));

    QCommandLineParser parser;
    parser.setApplicationDescription(i18n("BrescaOS's software manager."));
    // Not addHelpOption(): it also adds --help-all, which lists Qt's own
    // options, such as a debugger's, that zum doesn't take.
    const QCommandLineOption helpOption({QStringLiteral("h"), QStringLiteral("help")}, i18n("Displays this help."));
    parser.addOption(helpOption);
    parser.addVersionOption();
    parser.process(app);
    if (parser.isSet(helpOption)) {
        parser.showHelp();
    }
    return 0;
}
