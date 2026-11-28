// What zum's command line needs of the terminal it shows things on.
#pragma once

#include <QString>

#include <cstdio>

namespace Terminal
{

// line as it can be shown: without what would change the terminal rather
// than show something (escape sequences: colors, the title, the clipboard
// with OSC 52, the cursor; every other control character but tabs, as
// spaces), and of what a progress bar redraws with carriage returns, only
// its last drawing.
QString cleanLine(const QString &line);

bool isTerminal(std::FILE *file);

// How many characters fit on a line of the terminal file is, 80 if it
// doesn't say.
int columns(std::FILE *file);

// Whether the locale's characters are UTF-8: ✓ and a spinner, or ASCII.
bool canShowUnicode();

// Whether the user answers yes, in their language (the locale's), to
// question, asked on stdout.
bool confirm(const QString &question);

}
