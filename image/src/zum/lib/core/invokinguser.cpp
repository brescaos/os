#include "invokinguser.h"

#include <QString>

#include <unistd.h>

std::optional<uid_t> invokingUserId()
{
    if (geteuid() != 0) {
        return std::nullopt;
    }
    for (const char *variable : {"SUDO_UID", "PKEXEC_UID"}) {
        bool isNumber = false;
        const uid_t uid = qEnvironmentVariable(variable).toUInt(&isNumber);
        if (isNumber) {
            return uid;
        }
    }
    return std::nullopt;
}
