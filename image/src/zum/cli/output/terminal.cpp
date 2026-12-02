#include "terminal.h"

#include <QRegularExpression>

#include <iostream>
#include <langinfo.h>
#include <string>
#include <sys/ioctl.h>
#include <unistd.h>

using namespace Qt::StringLiterals;

namespace Terminal
{

QString cleanLine(const QString &line)
{
    // CSI (ESC [ … final byte), OSC, DCS, APC, PM and SOS (ESC ] P _ ^ X …,
    // ended by BEL or ESC \, or the line's end), or any other ESC with the
    // character after it.
    static const QRegularExpression escapeSequence(
        u"\\x1b\\[[\\x30-\\x3f]*[\\x20-\\x2f]*[\\x40-\\x7e]?|\\x1b[\\]P_^X][^\\x07\\x1b]*(?:\\x07|\\x1b\\\\)?|\\x1b."_s);
    QString cleaned = line.mid(line.lastIndexOf(u'\r') + 1);
    cleaned.remove(escapeSequence);
    QString shown;
    shown.reserve(cleaned.size());
    for (const QChar character : std::as_const(cleaned)) {
        if (character == u'\t') {
            shown += u' ';
        } else if (character.category() != QChar::Other_Control) {
            shown += character;
        }
    }
    return shown;
}

bool isTerminal(std::FILE *file)
{
    return isatty(fileno(file)) == 1;
}

int columns(std::FILE *file)
{
    winsize size{};
    if (ioctl(fileno(file), TIOCGWINSZ, &size) != 0 || size.ws_col == 0) {
        return 80;
    }
    return size.ws_col;
}

bool canShowUnicode()
{
    return QByteArrayView(nl_langinfo(CODESET)) == "UTF-8";
}

bool confirm(const QString &question)
{
    std::printf("%s ", qPrintable(question));
    std::fflush(stdout);
    std::string answer;
    if (!std::getline(std::cin, answer)) {
        return false;
    }
    // The locale's own: "s" is yes in Spanish and Catalan too.
    const QRegularExpression yes(QString::fromLocal8Bit(nl_langinfo(YESEXPR)));
    return yes.isValid() && yes.match(QString::fromLocal8Bit(answer)).hasMatch();
}

}
