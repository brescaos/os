// What zum install and zum uninstall --format=json write: JSON Lines, one object a line.
#include "../../../cli/output/installjson.h"
#include "../../../lib/packages/package.h"

#include <KJob>

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTest>
#include <QTimeZone>

#include <cstdio>

using namespace Qt::StringLiterals;

namespace
{

// A job the test drives: it sets its percent when told to.
class TestJob : public KJob
{
public:
    using KJob::setPercent;

    void start() override
    {
    }
};

}

class InstallJsonTest : public QObject
{
    Q_OBJECT

private:
    const Package m_kate{.source = u"flatpak"_s, .id = u"org.kde.kate"_s, .name = u"Kate"_s, .version = {}, .description = {},
                         .shortId = u"kate"_s};
    const QDateTime m_time{QDate(2026, 12, 5), QTime(10, 0), QTimeZone::UTC};

    // What was written to screen.
    static QString readScreen(std::FILE *screen)
    {
        std::fflush(screen);
        std::rewind(screen);
        QFile file;
        if (!file.open(screen, QIODevice::ReadOnly)) {
            return {};
        }
        return QString::fromUtf8(file.readAll());
    }

    // Every line of what was written to screen, parsed; none if one isn't JSON.
    static QList<QJsonObject> readObjects(std::FILE *screen)
    {
        const QString written = readScreen(screen);
        if (!written.endsWith(u'\n')) {
            return {};
        }
        QList<QJsonObject> objects;
        for (const QString &line : written.chopped(1).split(u'\n')) {
            QJsonParseError error;
            const QJsonDocument document = QJsonDocument::fromJson(line.toUtf8(), &error);
            if (error.error != QJsonParseError::NoError || !document.isObject()) {
                return {};
            }
            objects << document.object();
        }
        return objects;
    }

private Q_SLOTS:
    void testWritesThePhaseThenEachPercent()
    {
        std::FILE *screen = std::tmpfile();
        TestJob job;
        writeInstallProgress(job, screen);
        job.setPercent(23);
        job.setPercent(23);
        job.setPercent(61);

        const QList<QJsonObject> objects = readObjects(screen);
        std::fclose(screen);
        QCOMPARE(objects.size(), 3);
        QCOMPARE(objects[0], (QJsonObject{{u"phase"_s, u"installing"_s}}));
        QCOMPARE(objects[1], (QJsonObject{{u"phase"_s, u"installing"_s}, {u"percent"_s, 23}}));
        QCOMPARE(objects[2], (QJsonObject{{u"phase"_s, u"installing"_s}, {u"percent"_s, 61}}));
    }

    void testWritesTheUninstallPhaseThenEachPercent()
    {
        std::FILE *screen = std::tmpfile();
        TestJob job;
        writeUninstallProgress(job, screen);
        job.setPercent(23);
        job.setPercent(23);
        job.setPercent(61);

        const QList<QJsonObject> objects = readObjects(screen);
        std::fclose(screen);
        QCOMPARE(objects.size(), 3);
        QCOMPARE(objects[0], (QJsonObject{{u"phase"_s, u"uninstalling"_s}}));
        QCOMPARE(objects[1], (QJsonObject{{u"phase"_s, u"uninstalling"_s}, {u"percent"_s, 23}}));
        QCOMPARE(objects[2], (QJsonObject{{u"phase"_s, u"uninstalling"_s}, {u"percent"_s, 61}}));
    }

    void testWritesTheResult()
    {
        std::FILE *screen = std::tmpfile();
        writeInstalled(m_kate, m_time, false, screen);
        writeInstalled(m_kate, m_time, true, screen);

        const QList<QJsonObject> objects = readObjects(screen);
        std::fclose(screen);
        QCOMPARE(objects.size(), 2);
        QJsonObject expected{{u"installed_at"_s, u"2026-12-05T10:00:00Z"_s},
                             {u"source"_s, u"flatpak"_s},
                             {u"id"_s, u"org.kde.kate"_s},
                             {u"name"_s, u"Kate"_s},
                             {u"already_installed"_s, false}};
        QCOMPARE(objects[0], expected);
        expected[u"already_installed"_s] = true;
        QCOMPARE(objects[1], expected);
    }

    void testWritesTheError()
    {
        std::FILE *screen = std::tmpfile();
        writeInstallError(m_kate, m_time, u"Kate couldn't be installed."_s, screen);

        const QList<QJsonObject> objects = readObjects(screen);
        std::fclose(screen);
        QCOMPARE(objects.size(), 1);
        QCOMPARE(objects[0],
                 (QJsonObject{{u"installed_at"_s, u"2026-12-05T10:00:00Z"_s},
                              {u"source"_s, u"flatpak"_s},
                              {u"id"_s, u"org.kde.kate"_s},
                              {u"name"_s, u"Kate"_s},
                              {u"error"_s, u"Kate couldn't be installed."_s}}));
    }

    void testWritesTheUninstallResult()
    {
        std::FILE *screen = std::tmpfile();
        writeUninstalled(m_kate, m_time, screen);

        const QList<QJsonObject> objects = readObjects(screen);
        std::fclose(screen);
        QCOMPARE(objects.size(), 1);
        QCOMPARE(objects[0],
                 (QJsonObject{{u"uninstalled_at"_s, u"2026-12-05T10:00:00Z"_s},
                              {u"source"_s, u"flatpak"_s},
                              {u"id"_s, u"org.kde.kate"_s},
                              {u"name"_s, u"Kate"_s}}));
    }

    void testWritesTheUninstallError()
    {
        std::FILE *screen = std::tmpfile();
        writeUninstallError(m_kate, m_time, u"Kate couldn't be removed."_s, screen);

        const QList<QJsonObject> objects = readObjects(screen);
        std::fclose(screen);
        QCOMPARE(objects.size(), 1);
        QCOMPARE(objects[0],
                 (QJsonObject{{u"uninstalled_at"_s, u"2026-12-05T10:00:00Z"_s},
                              {u"source"_s, u"flatpak"_s},
                              {u"id"_s, u"org.kde.kate"_s},
                              {u"name"_s, u"Kate"_s},
                              {u"error"_s, u"Kate couldn't be removed."_s}}));
    }

    void testWritesTheErrorBeforeTheJob()
    {
        std::FILE *screen = std::tmpfile();
        writeErrorBeforeJob(u"nothing is called \"gimp\"."_s, screen);

        const QList<QJsonObject> objects = readObjects(screen);
        std::fclose(screen);
        QCOMPARE(objects.size(), 1);
        QCOMPARE(objects[0], (QJsonObject{{u"error"_s, u"nothing is called \"gimp\"."_s}}));
    }
};

QTEST_GUILESS_MAIN(InstallJsonTest)
#include "installjsontest.moc"
