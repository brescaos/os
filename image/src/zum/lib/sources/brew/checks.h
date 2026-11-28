// What zum checks before root touches anything of Homebrew's: that someone
// else can't change the folders it writes to, and that the account linuxbrew
// and its home are zum's, never someone else's taken over. Each returns why
// not, translated, or nothing.
#pragma once

#include "paths.h"

#include <QString>

#include <optional>

namespace Brew
{

// Whether path is there, as it is (lstat: a link isn't followed).
bool exists(const QString &path);

// Why root shouldn't write to paths.optFolder or paths.binFolder (or, while
// it isn't there, the folder it goes in): each must be a real folder, root's,
// that only root can write to.
QString checkRootFolders(const Paths &paths);

// Whether paths.link() is zum's link to the shim.
bool isZumsLink(const Paths &paths);

struct Account {
    uid_t uid = 0;
    gid_t gid = 0;
};

// linuxbrew from its passwd entry (getent passwd linuxbrew), if it's zum's:
// a system account that can't log in, its home paths.home(); otherwise
// error says why.
std::optional<Account> readAccount(const QString &passwdEntry, const Paths &paths, QString &error);

// Why account isn't zum's, from wheel's group entry (getent group wheel,
// empty without one): linuxbrew is never an administrator.
QString checkNotInWheel(const Account &account, const QString &wheelEntry);

// Why paths.home(), which is there, isn't account's: a real folder of its,
// that others can't write to.
QString checkHome(const Paths &paths, const Account &account);

}
