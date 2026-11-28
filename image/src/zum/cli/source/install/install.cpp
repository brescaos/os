#include "install.h"

#include "../../commandline.h"
#include "../../../lib/sources/brew/jobs/install.h"
#include "../source.h"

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
    checkSource(parser.positionalArguments());
    if (geteuid() != 0) {
        exitWithError(i18n("run it with sudo: sudo zum source install brew"));
    }

    Brew::InstallJob job;
    return runJob(job);
}
