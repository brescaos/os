// What every level of the command line does with its arguments: its one
// argument, its subcommands and the sources asked for.
#include "../../../cli/core/arguments.h"
#include "../../../cli/core/error.h"
#include "../../../lib/sources/source.h"

#include <QCommandLineParser>
#include <QTest>

#include <functional>

using namespace Qt::StringLiterals;

class ArgumentsTest : public QObject
{
    Q_OBJECT

private:
    static QStringList m_ranArguments;

    static int runFirst(const QStringList &arguments)
    {
        m_ranArguments = arguments;
        return 3;
    }

    static int runSecond(const QStringList &)
    {
        return 4;
    }

    // parser, with arguments after the program's name parsed.
    static void parse(QCommandLineParser &parser, const QStringList &arguments)
    {
        parseArguments(parser, QStringList{u"zum"_s} + arguments, u"Usage: zum"_s);
    }

    static QString errorOf(const std::function<void()> &run)
    {
        try {
            run();
        } catch (const ZumError &error) {
            return error.message;
        }
        return {};
    }

private Q_SLOTS:
    void testTakesTheOnlyArgument()
    {
        QCommandLineParser parser;
        parse(parser, {u"node"_s});
        QCOMPARE(takeOnlyArgument(parser, u"missing name"_s), u"node"_s);
    }

    void testRefusesNoArgumentOrMore()
    {
        QCommandLineParser none;
        parse(none, {});
        QCOMPARE(errorOf([&none] { takeOnlyArgument(none, u"missing name"_s); }), u"missing name"_s);

        QCommandLineParser spaces;
        parse(spaces, {u"  "_s});
        QCOMPARE(errorOf([&spaces] { takeOnlyArgument(spaces, u"missing name"_s); }), u"missing name"_s);

        QCommandLineParser more;
        parse(more, {u"node"_s, u"extra"_s});
        QCOMPARE(errorOf([&more] { takeOnlyArgument(more, u"missing name"_s); }), u"unexpected argument: extra"_s);
    }

    void testRefusesAnUnknownOption()
    {
        QCommandLineParser parser;
        QCOMPARE(errorOf([&parser] { parse(parser, {u"--nonexistent"_s}); }), u"Unknown option 'nonexistent'."_s);
    }

    void testAsksForTheSourcesSet()
    {
        QCommandLineParser none;
        addSourceOptions(none);
        parse(none, {});
        QVERIFY(sourcesAskedIn(none).isEmpty());

        QCommandLineParser flatpak;
        addSourceOptions(flatpak);
        parse(flatpak, {u"--flatpak"_s});
        const QList<const Source *> asked = sourcesAskedIn(flatpak);
        QCOMPARE(asked.size(), 1);
        QCOMPARE(asked.first()->id(), u"flatpak"_s);
    }

    void testAsksForTheFormat()
    {
        QCommandLineParser none;
        addFormatOption(none);
        parse(none, {});
        QCOMPARE(formatAskedIn(none), u"text"_s);

        QCommandLineParser json;
        addFormatOption(json);
        parse(json, {u"--format=json"_s});
        QCOMPARE(formatAskedIn(json), u"json"_s);

        QCommandLineParser unknown;
        addFormatOption(unknown);
        parse(unknown, {u"--format=xml"_s});
        QCOMPARE(errorOf([&unknown] {
                     formatAskedIn(unknown);
                 }),
                 u"unknown format: xml. Formats: json, text"_s);
    }

    void testRunsTheSubcommandWithWhatFollowsIt()
    {
        const QList<Subcommand> subcommands{{u"first"_s, u"The first."_s, runFirst}, {u"second"_s, u"The second."_s, runSecond}};
        QCommandLineParser parser;
        addSubcommands(parser, subcommands);
        parse(parser, {u"first"_s, u"--brew"_s, u"node"_s});
        QCOMPARE(runSubcommand(parser, u"zum"_s, subcommands), 3);
        QCOMPARE(m_ranArguments, (QStringList{u"first"_s, u"--brew"_s, u"node"_s}));
    }

    void testRefusesAMissingOrUnknownSubcommand()
    {
        const QList<Subcommand> subcommands{{u"first"_s, u"The first."_s, runFirst}, {u"second"_s, u"The second."_s, runSecond}};
        QCommandLineParser none;
        addSubcommands(none, subcommands);
        parse(none, {});
        QCOMPARE(errorOf([&] { runSubcommand(none, u"zum"_s, subcommands); }),
                 u"missing command: run 'zum --help' to see them."_s);

        QCommandLineParser unknown;
        addSubcommands(unknown, subcommands);
        parse(unknown, {u"third"_s});
        QCOMPARE(errorOf([&] { runSubcommand(unknown, u"zum"_s, subcommands); }),
                 u"unknown command: third. Commands: first, second"_s);
    }
};

QStringList ArgumentsTest::m_ranArguments;

QTEST_GUILESS_MAIN(ArgumentsTest)
#include "argumentstest.moc"
