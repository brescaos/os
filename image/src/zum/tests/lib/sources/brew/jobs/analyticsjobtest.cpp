// Turning Homebrew's analytics on and off: brew, as linuxbrew, sandboxed.
#include "fakesystemtest.h"

#include "../../../../../lib/sources/brew/jobs/analyticsjob.h"

using namespace Qt::StringLiterals;

class AnalyticsJobTest : public FakeSystemTest
{
    Q_OBJECT

public:
    AnalyticsJobTest()
        : FakeSystemTest(u"zum-brew-analytics"_s)
    {
    }

private Q_SLOTS:
    void init()
    {
        setUpFakeSystem();
        // The fake brew, where the fake installer installs it.
        QVERIFY(QDir().mkpath(m_paths.prefix() + u"/bin"_s));
        QFile brew(fake(u"brew"_s));
        QVERIFY(brew.open(QIODevice::ReadOnly));
        writeFile(m_paths.brew(), brew.readAll().replace("@FAKES@", m_fakes.toUtf8()));
        QVERIFY(QFile::setPermissions(m_paths.brew(), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
    }

    void testTurnsThemOnOrOff_data()
    {
        QTest::addColumn<bool>("isOn");
        QTest::newRow("on") << true;
        QTest::newRow("off") << false;
    }

    void testTurnsThemOnOrOff()
    {
        QFETCH(bool, isOn);
        Brew::AnalyticsJob job(isOn, m_paths);
        job.setAutoDelete(false);
        QVERIFY(job.exec());
        const QString state = isOn ? u"on"_s : u"off"_s;
        QCOMPARE(calls(), (QStringList{sandboxed(1, m_paths.brew(), {u"analytics"_s, state}), call(u"brew"_s, {u"analytics"_s, state})}));
    }

    void testFailsWhenBrewDoes()
    {
        writeFile(fake(u"fail-brew-analytics"_s));
        Brew::AnalyticsJob job(true, m_paths);
        job.setAutoDelete(false);
        QVERIFY(!job.exec());
        QCOMPARE(job.errorText(), u"Homebrew's analytics couldn't be turned on."_s);
    }
};

QTEST_GUILESS_MAIN(AnalyticsJobTest)
#include "analyticsjobtest.moc"
