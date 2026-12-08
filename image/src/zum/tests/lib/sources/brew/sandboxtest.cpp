// The systemd-run command line every command of Homebrew runs with.
#include "../../../../lib/sources/brew/sandbox.h"

#include <QTest>

using namespace Qt::StringLiterals;

class SandboxTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init()
    {
        qputenv("LANG", "es_ES.UTF-8");
    }

    void testRunsAsLinuxbrewInItsSandbox()
    {
        // What zum's environment has that could run code doesn't reach it.
        qputenv("BASH_ENV", "/tmp/evil");
        qputenv("HOMEBREW_NO_SANDBOX", "1");
        const Brew::Paths paths{.optFolder = u"/test/opt"_s};

        const QStringList expected{
            u"--unit=zum-brew-1-1"_s,
            u"--uid=linuxbrew"_s,
            u"--gid=linuxbrew"_s,
            u"--pipe"_s,
            u"--wait"_s,
            u"--collect"_s,
            u"--quiet"_s,
            u"--property=WorkingDirectory=/test/opt/linuxbrew"_s,
            u"--property=ProtectSystem=strict"_s,
            u"--property=ReadWritePaths=/test/opt/linuxbrew"_s,
            u"--property=ProtectHome=yes"_s,
            u"--property=PrivateTmp=yes"_s,
            u"--property=PrivateDevices=yes"_s,
            u"--property=NoNewPrivileges=yes"_s,
            u"--property=CapabilityBoundingSet="_s,
            u"--property=ProtectKernelTunables=yes"_s,
            u"--property=ProtectKernelModules=yes"_s,
            u"--property=ProtectKernelLogs=yes"_s,
            u"--property=ProtectControlGroups=yes"_s,
            u"--property=LockPersonality=yes"_s,
            u"--property=RestrictRealtime=yes"_s,
            u"--setenv=HOME=/test/opt/linuxbrew"_s,
            u"--setenv=USER=linuxbrew"_s,
            u"--setenv=LOGNAME=linuxbrew"_s,
            u"--setenv=PATH=/usr/bin:/usr/sbin:/test/opt/linuxbrew/brew/bin"_s,
            u"--setenv=LANG=es_ES.UTF-8"_s,
            u"--"_s,
            u"/usr/bin/curl"_s,
            u"-fsSL"_s,
        };
        QCOMPARE(Brew::sandboxArguments(paths, u"zum-brew-1-1"_s, paths.curl, {u"-fsSL"_s}), expected);
    }

    void testAddsTheEnvironmentItsGiven()
    {
        const QStringList arguments = Brew::sandboxArguments({}, u"unit"_s, u"/usr/bin/bash"_s, {},
                                                             {u"NONINTERACTIVE=1"_s, u"HOMEBREW_NO_SUDO=1"_s});
        const qsizetype separator = arguments.indexOf(u"--"_s);
        QCOMPARE(arguments.mid(separator - 3, 3),
                 (QStringList{u"--setenv=LANG=es_ES.UTF-8"_s, u"--setenv=NONINTERACTIVE=1"_s, u"--setenv=HOMEBREW_NO_SUDO=1"_s}));
    }

    void testKeepsTheArgumentsAsTheyAre()
    {
        const QStringList programArguments{u"--path=/var/opt/linuxbrew/brew"_s, u"a b"_s, u"--"_s, u"-p"_s};
        const QStringList arguments = Brew::sandboxArguments({}, u"unit"_s, u"/usr/bin/bash"_s, programArguments);
        QCOMPARE(arguments.mid(arguments.indexOf(u"--"_s) + 1), QStringList{u"/usr/bin/bash"_s} + programArguments);
    }

    void testReplacesAnInvalidLang_data()
    {
        QTest::addColumn<QByteArray>("lang");
        QTest::addColumn<QString>("expected");
        QTest::newRow("a locale") << QByteArray("ca_ES.UTF-8") << u"ca_ES.UTF-8"_s;
        QTest::newRow("a locale with a modifier") << QByteArray("ca_ES.UTF-8@valencia") << u"ca_ES.UTF-8@valencia"_s;
        QTest::newRow("empty") << QByteArray() << u"C.UTF-8"_s;
        QTest::newRow("a space") << QByteArray("es_ES.UTF-8 --uid=root") << u"C.UTF-8"_s;
        QTest::newRow("a semicolon") << QByteArray("es;id") << u"C.UTF-8"_s;
        QTest::newRow("a newline") << QByteArray("es\nPATH=/tmp") << u"C.UTF-8"_s;
        QTest::newRow("a path") << QByteArray("../../tmp/locale") << u"C.UTF-8"_s;
    }

    void testReplacesAnInvalidLang()
    {
        QFETCH(QByteArray, lang);
        QFETCH(QString, expected);
        qputenv("LANG", lang);
        QVERIFY(Brew::sandboxArguments({}, u"unit"_s, u"/usr/bin/bash"_s, {}).contains(u"--setenv=LANG="_s + expected));
    }
};

QTEST_GUILESS_MAIN(SandboxTest)
#include "sandboxtest.moc"
