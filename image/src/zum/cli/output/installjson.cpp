#include "installjson.h"

#include "../../lib/packages/package.h"

#include <KJob>

#include <QJsonDocument>
#include <QJsonObject>

using namespace Qt::StringLiterals;

namespace
{

void writeLine(const QJsonObject &object, std::FILE *screen)
{
    std::fprintf(screen, "%s\n", QJsonDocument(object).toJson(QJsonDocument::Compact).constData());
    // A program reads it as it comes: stdout into a pipe is buffered.
    std::fflush(screen);
}

// What every result has.
QJsonObject resultObject(const Package &package, const QDateTime &installedAt)
{
    return {
        {u"installed_at"_s, installedAt.toString(Qt::ISODate)},
        {u"source"_s, package.source},
        {u"id"_s, package.id},
        {u"name"_s, package.name},
    };
}

}

void writeInstallProgress(KJob &job, std::FILE *screen)
{
    writeLine({{u"phase"_s, u"installing"_s}}, screen);
    QObject::connect(&job, &KJob::percentChanged, &job, [screen](KJob *, unsigned long percent) {
        writeLine({{u"phase"_s, u"installing"_s}, {u"percent"_s, qint64(percent)}}, screen);
    });
}

void writeInstalled(const Package &package, const QDateTime &installedAt, bool isAlreadyInstalled, std::FILE *screen)
{
    QJsonObject result = resultObject(package, installedAt);
    result.insert(u"already_installed"_s, isAlreadyInstalled);
    writeLine(result, screen);
}

void writeInstallError(const Package &package, const QDateTime &installedAt, const QString &error, std::FILE *screen)
{
    QJsonObject result = resultObject(package, installedAt);
    result.insert(u"error"_s, error);
    writeLine(result, screen);
}
