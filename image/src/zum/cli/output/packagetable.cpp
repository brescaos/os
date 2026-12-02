#include "packagetable.h"

#include "terminal.h"

#include <KLocalizedString>

using namespace Qt::StringLiterals;

QString formatPackageTable(const QList<Package> &packages, bool isTerminal, int columns)
{
    QList<QStringList> rows{{i18n("Name"), i18n("Id"), i18n("Version"), i18n("Source"), i18n("Description")}};
    for (const Package &package : packages) {
        rows << QStringList{package.name, package.id, package.version, package.source, package.description};
        for (QString &field : rows.last()) {
            field = Terminal::cleanLine(field);
        }
    }
    // Every column as wide as its widest field, but the description, last.
    QList<qsizetype> widths(rows.first().size() - 1, 0);
    for (const QStringList &row : std::as_const(rows)) {
        for (qsizetype column = 0; column < widths.size(); ++column) {
            widths[column] = qMax(widths.at(column), row.at(column).size());
        }
    }
    const qsizetype separatorWidth = 2;
    qsizetype descriptionColumn = 0;
    for (const qsizetype width : std::as_const(widths)) {
        descriptionColumn += width + separatorWidth;
    }
    const qsizetype descriptionWidth = columns - descriptionColumn;

    QString table;
    for (qsizetype index = 0; index < rows.size(); ++index) {
        const QStringList &row = rows.at(index);
        QString line;
        for (qsizetype column = 0; column < widths.size(); ++column) {
            line += row.at(column).leftJustified(widths.at(column) + separatorWidth);
        }
        QString description = row.last();
        if (isTerminal && description.size() > descriptionWidth) {
            description = description.left(qMax(descriptionWidth - 3, 0)).trimmed() + u"..."_s;
        }
        line = (line + description).trimmed();
        table += (isTerminal && index == 0 ? u"\x1b[1m"_s + line + u"\x1b[0m"_s : line) + u'\n';
    }
    return table;
}
