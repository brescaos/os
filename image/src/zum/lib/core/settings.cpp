#include "settings.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>

using namespace Qt::StringLiterals;

namespace Settings
{

bool isSourceEnabled(const QString &source, const QString &path)
{
    return QSettings(path, QSettings::IniFormat).value(u"Sources/"_s + source, true).toBool();
}

bool setSourceEnabled(const QString &source, bool isEnabled, const QString &path)
{
    if (!QDir().mkpath(QFileInfo(path).path())) {
        return false;
    }
    QSettings settings(path, QSettings::IniFormat);
    settings.setValue(u"Sources/"_s + source, isEnabled);
    settings.sync();
    // Everyone reads it, whatever root's umask.
    return settings.status() == QSettings::NoError
        && QFile::setPermissions(path, QFile::ReadOwner | QFile::WriteOwner | QFile::ReadGroup | QFile::ReadOther);
}

}
