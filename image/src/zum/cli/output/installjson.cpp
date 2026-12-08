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

// {"phase":phase} at once, then the same with "percent" each time job's
// percent changes.
void writeProgress(KJob &job, const QString &phase, std::FILE *screen)
{
    writeLine({{u"phase"_s, phase}}, screen);
    QObject::connect(&job, &KJob::percentChanged, &job, [phase, screen](KJob *, unsigned long percent) {
        writeLine({{u"phase"_s, phase}, {u"percent"_s, qint64(percent)}}, screen);
    });
}

// What every result has; timeKey: installed_at or uninstalled_at.
QJsonObject resultObject(const QString &timeKey, const Package &package, const QDateTime &finishedAt)
{
    return {
        {timeKey, finishedAt.toString(Qt::ISODate)},
        {u"source"_s, package.source},
        {u"id"_s, package.id},
        {u"name"_s, package.name},
    };
}

}

void writeInstallProgress(KJob &job, std::FILE *screen)
{
    writeProgress(job, u"installing"_s, screen);
}

void writeInstalled(const Package &package, const QDateTime &installedAt, bool isAlreadyInstalled, std::FILE *screen)
{
    QJsonObject result = resultObject(u"installed_at"_s, package, installedAt);
    result.insert(u"already_installed"_s, isAlreadyInstalled);
    writeLine(result, screen);
}

void writeInstallError(const Package &package, const QDateTime &installedAt, const QString &error, std::FILE *screen)
{
    QJsonObject result = resultObject(u"installed_at"_s, package, installedAt);
    result.insert(u"error"_s, error);
    writeLine(result, screen);
}

void writeUninstallProgress(KJob &job, std::FILE *screen)
{
    writeProgress(job, u"uninstalling"_s, screen);
}

void writeUninstalled(const Package &package, const QDateTime &uninstalledAt, std::FILE *screen)
{
    writeLine(resultObject(u"uninstalled_at"_s, package, uninstalledAt), screen);
}

void writeUninstallError(const Package &package, const QDateTime &uninstalledAt, const QString &error, std::FILE *screen)
{
    QJsonObject result = resultObject(u"uninstalled_at"_s, package, uninstalledAt);
    result.insert(u"error"_s, error);
    writeLine(result, screen);
}

void writeErrorBeforeJob(const QString &error, std::FILE *screen)
{
    writeLine({{u"error"_s, error}}, screen);
}
