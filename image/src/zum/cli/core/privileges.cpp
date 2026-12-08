#include "privileges.h"

#include "error.h"
#include "../../lib/core/invokinguser.h"

#include <KLocalizedString>

#include <QCoreApplication>
#include <QFile>
#include <QList>

#include <cerrno>
#include <cstring>
#include <unistd.h>

void requireUser(const QString &error)
{
    if (geteuid() == 0) {
        throw ZumError{error};
    }
}

void requireRoot(const QString &error)
{
    if (geteuid() != 0) {
        throw ZumError{error};
    }
}

void requireUserOrSudo()
{
    if (geteuid() == 0 && !invokingUserId()) {
        throw ZumError{i18n("run it as your user, with or without sudo.")};
    }
}

void runWithSudo(const QStringList &arguments)
{
    QList<QByteArray> encodedArguments{"/usr/bin/sudo", "--", QFile::encodeName(QCoreApplication::applicationFilePath())};
    for (const QString &argument : arguments) {
        encodedArguments << argument.toLocal8Bit();
    }
    QList<char *> argv;
    for (QByteArray &argument : encodedArguments) {
        argv << argument.data();
    }
    argv << nullptr;
    execv(argv.first(), argv.data());
    throw ZumError{i18n("sudo couldn't be run: %1", QString::fromLocal8Bit(std::strerror(errno)))};
}
