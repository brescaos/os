#include "checks.h"

#include <KLocalizedString>

#include <QFile>
#include <QFileInfo>
#include <QStringList>

#include <cerrno>
#include <cstring>
#include <sys/stat.h>

using namespace Qt::StringLiterals;

namespace Brew
{

namespace
{

bool readStatus(const QString &path, struct stat &status)
{
    return lstat(QFile::encodeName(path).constData(), &status) == 0;
}

QString checkRootFolder(const QString &folder, uid_t rootUid)
{
    struct stat status;
    if (!readStatus(folder, status)) {
        return i18n("%1 can't be read: %2", folder, QString::fromLocal8Bit(std::strerror(errno)));
    }
    if (!S_ISDIR(status.st_mode) || status.st_uid != rootUid || (status.st_mode & (S_IWGRP | S_IWOTH)) != 0) {
        return i18n("%1 must be a folder of root's that only root can write to.", folder);
    }
    return {};
}

}

bool exists(const QString &path)
{
    struct stat status;
    return readStatus(path, status);
}

QString checkRootFolders(const Paths &paths)
{
    // Someone could put something in them, or replace them, before root
    // writes there.
    const QString error = checkRootFolder(paths.optFolder, paths.rootUid);
    if (!error.isEmpty()) {
        return error;
    }
    if (exists(paths.binFolder)) {
        return checkRootFolder(paths.binFolder, paths.rootUid);
    }
    // Not there yet: the folder root creates it in. /usr/local is a link on
    // Fedora bootc, in the read-only /usr: what it links to. (canonicalPath()
    // of what isn't there would be ".", the current folder.)
    const QString parent = QFileInfo(QFileInfo(paths.binFolder).absolutePath()).canonicalFilePath();
    return checkRootFolder(parent.isEmpty() ? QFileInfo(paths.binFolder).absolutePath() : parent, paths.rootUid);
}

bool isZumsLink(const Paths &paths)
{
    return QFileInfo(paths.link()).isSymLink() && QFile::symLinkTarget(paths.link()) == QFileInfo(paths.shim).absoluteFilePath();
}

std::optional<Account> readAccount(const QString &passwdEntry, const Paths &paths, QString &error)
{
    // name:password:uid:gid:gecos:home:shell
    const QStringList fields = passwdEntry.trimmed().split(u':');
    bool isUidValid = false;
    bool isGidValid = false;
    const uint uid = fields.value(2).toUInt(&isUidValid);
    const uint gid = fields.value(3).toUInt(&isGidValid);
    if (fields.size() != 7 || fields.at(0) != account || !isUidValid || !isGidValid) {
        error = i18n("the user %1 can't be read.", account);
    } else if (uid < 1 || uid > paths.lastSystemUid) {
        error = i18n("the user %1 already exists, and isn't a system account: zum doesn't take it over.", account);
    } else if (fields.at(6) != noLoginShell) {
        error = i18n("the user %1 already exists, and can log in: zum doesn't take it over.", account);
    } else if (fields.at(5) != paths.home()) {
        error = i18n("the user %1 already exists, and its home isn't %2: zum doesn't take it over.", account, paths.home());
    } else {
        return Account{.uid = uid, .gid = gid};
    }
    return std::nullopt;
}

QString checkNotInWheel(const Account &linuxbrew, const QString &wheelEntry)
{
    // name:password:gid:members
    const QStringList fields = wheelEntry.trimmed().split(u':');
    if (fields.size() == 4 && (fields.at(2).toUInt() == linuxbrew.gid || fields.at(3).split(u',').contains(account))) {
        return i18n("the user %1 already exists, and is an administrator (group wheel): zum doesn't take it over.", account);
    }
    return {};
}

QString checkHome(const Paths &paths, const Account &linuxbrew)
{
    struct stat status;
    if (!readStatus(paths.home(), status) || !S_ISDIR(status.st_mode) || status.st_uid != linuxbrew.uid
        || (status.st_mode & S_IWOTH) != 0) {
        return i18n("%1 is already there, and isn't the folder of the user %2: zum doesn't take it over.", paths.home(), account);
    }
    return {};
}

}
