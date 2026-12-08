// What throwIfAnyFailed() throws when jobs failed: their errors, already
// shown.
#include "../../../cli/core/error.h"
#include "../../../cli/core/jobrunner.h"
#include "../../../cli/output/progress.h"
#include "../../../lib/core/job.h"

#include <QTest>

using namespace Qt::StringLiterals;

namespace
{

// A job the test ends as it's told.
class TestJob : public Job
{
public:
    using KJob::setError;
    using KJob::setErrorText;

    TestJob()
        : Job(nullptr)
    {
    }

    void start() override
    {
    }
};

}

class JobRunnerTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void testThrowsNothingWithoutFailures()
    {
        const Progress progress(stderr, [](const QString &) {});
        TestJob succeeded;
        throwIfAnyFailed({&succeeded}, progress);
    }

    // Each error once, in the jobs' order (cancelled, every job says so).
    void testThrowsTheFailedJobsErrorsAlreadyShown()
    {
        const Progress progress(stderr, [](const QString &) {});
        TestJob succeeded;
        TestJob flatpakFailed;
        flatpakFailed.setError(KJob::UserDefinedError);
        flatpakFailed.setErrorText(u"flatpak failed."_s);
        TestJob brewFailed;
        brewFailed.setError(KJob::UserDefinedError);
        brewFailed.setErrorText(u"brew failed."_s);
        TestJob brewFailedAgain;
        brewFailedAgain.setError(KJob::UserDefinedError);
        brewFailedAgain.setErrorText(u"brew failed."_s);
        try {
            throwIfAnyFailed({&succeeded, &flatpakFailed, &brewFailed, &brewFailedAgain}, progress);
            QFAIL("nothing was thrown");
        } catch (const ZumError &error) {
            QCOMPARE(error.message, u"flatpak failed.\nbrew failed."_s);
            QVERIFY(error.isAlreadyShown);
            QCOMPARE(error.exitStatus, 1);
        }
    }
};

QTEST_GUILESS_MAIN(JobRunnerTest)
#include "jobrunnertest.moc"
