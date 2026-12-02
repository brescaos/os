// What shows on the terminal of what the commands print: nothing that
// changes the terminal instead.
#include "../../../cli/output/terminal.h"

#include <QTest>

using namespace Qt::StringLiterals;

class TerminalTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void testCleansWhatWouldChangeTheTerminal_data()
    {
        QTest::addColumn<QString>("line");
        QTest::addColumn<QString>("shown");
        QTest::newRow("plain") << u"==> Pouring portable-ruby"_s << u"==> Pouring portable-ruby"_s;
        QTest::newRow("accents") << u"Instal·lació a mitges, ñ"_s << u"Instal·lació a mitges, ñ"_s;
        QTest::newRow("colors") << u"\x1b[1;32m==>\x1b[0m done"_s << u"==> done"_s;
        QTest::newRow("the cursor") << u"a\x1b[2Ab\x1b[Kc"_s << u"abc"_s;
        QTest::newRow("the clipboard (OSC 52)") << u"a\x1b]52;c;ZXZpbA==\x07" "b"_s << u"ab"_s;
        QTest::newRow("the title, ended by ESC \\") << u"a\x1b]0;fake title\x1b\\b"_s << u"ab"_s;
        QTest::newRow("an OSC never ended") << u"a\x1b]52;c;ZXZpbA=="_s << u"a"_s;
        QTest::newRow("another escape") << u"a\x1b" "cb"_s << u"ab"_s;
        QTest::newRow("a progress bar") << u"#   10%\r####  40%\r######## 100%"_s << u"######## 100%"_s;
        QTest::newRow("a bell and a backspace") << u"a\x07\x08" "b"_s << u"ab"_s;
        QTest::newRow("C1 controls") << u"a\u009b31mb\u0085c"_s << u"a31mbc"_s;
        QTest::newRow("tabs") << u"a\tb"_s << u"a b"_s;
    }

    void testCleansWhatWouldChangeTheTerminal()
    {
        QFETCH(QString, line);
        QFETCH(QString, shown);
        QCOMPARE(Terminal::cleanLine(line), shown);
    }
};

QTEST_GUILESS_MAIN(TerminalTest)
#include "terminaltest.moc"
