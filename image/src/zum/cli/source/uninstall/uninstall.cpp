#include "uninstall.h"

#include "../../commandline.h"
#include "../../../lib/sources/brew/jobs/uninstall.h"
#include "../source.h"

#include <KLocalizedString>

#include <QCommandLineParser>
#include <QRegularExpression>

#include <cstdio>
#include <iostream>
#include <langinfo.h>
#include <string>
#include <unistd.h>

using namespace Qt::StringLiterals;

namespace
{

// Whether the user answers yes, in their language, to question.
bool confirm(const QString &question)
{
    std::printf("%s ", qPrintable(question));
    std::fflush(stdout);
    std::string answer;
    if (!std::getline(std::cin, answer)) {
        return false;
    }
    // The locale's own: "s" is yes in Spanish and Catalan too.
    const QRegularExpression yes(QString::fromLocal8Bit(nl_langinfo(YESEXPR)));
    return yes.isValid() && yes.match(QString::fromLocal8Bit(answer)).hasMatch();
}

}

int runSourceUninstall(const QStringList &arguments)
{
    QCommandLineParser parser;
    parser.setApplicationDescription(i18n("Removes a source of software and everything installed from it, for every user."));
    parser.addPositionalArgument(u"source"_s, i18n("The source to remove: brew (Homebrew)."));
    const QCommandLineOption yesOption({u"y"_s, u"yes"_s}, i18n("Removes it without asking first."));
    parser.addOption(yesOption);
    parseArguments(parser, arguments, i18n("Usage: zum source uninstall [options] <source>"));
    checkSource(parser.positionalArguments());
    if (geteuid() != 0) {
        exitWithError(i18n("run it with sudo: sudo zum source uninstall brew"));
    }
    if (!parser.isSet(yesOption)) {
        if (!isatty(STDIN_FILENO)) {
            exitWithError(i18n("there's no terminal to ask on: run it with --yes to remove Homebrew without asking."));
        }
        if (!confirm(i18n("Remove Homebrew and everything installed with it, for every user? [y/N]"))) {
            return 1;
        }
    }

    Brew::UninstallJob job;
    return runJob(job);
}
