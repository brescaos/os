#include "install.h"

#include "../../commandline.h"

#include <KLocalizedString>

#include <QCommandLineParser>

#include <unistd.h>

using namespace Qt::StringLiterals;

int runSourceInstall(const QStringList &arguments)
{
    QCommandLineParser parser;
    parser.setApplicationDescription(i18n("Installs a source of software and enables it."));
    parser.addPositionalArgument(u"source"_s, i18n("The source to install: brew (Homebrew)."));
    parseArguments(parser, arguments, i18n("Usage: zum source install [options] <source>"));

    const QStringList positionalArguments = parser.positionalArguments();
    if (positionalArguments.isEmpty()) {
        exitWithError(i18n("missing source. Sources: %1", u"brew"_s));
    }
    if (positionalArguments.size() > 1) {
        exitWithError(i18n("unexpected argument: %1", positionalArguments.at(1)));
    }
    const QString &source = positionalArguments.first();
    if (source != u"brew"_s) {
        exitWithError(i18n("unknown source: %1. Sources: %2", source, u"brew"_s));
    }
    if (geteuid() != 0) {
        exitWithError(i18n("run it with sudo: sudo zum source install brew"));
    }
    exitWithError(i18n("installing Homebrew isn't implemented yet."));
}
