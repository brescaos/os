#include "packageinfoformat.h"

#include "terminal.h"

#include <KLocalizedString>

#include <QStringList>

using namespace Qt::StringLiterals;

QString formatInfo(const PackageInfo &info, bool isTerminal)
{
    // On a terminal, the labels in gray and the name in bold; elsewhere
    // "Label: value", for scripts.
    const auto color = [isTerminal](const QString &text, const QString &code) {
        return isTerminal ? u"\x1b["_s + code + u'm' + text + u"\x1b[0m"_s : text;
    };
    // What the source says, cleaned, or "unknown", gray and italic.
    const auto shown = [&color](const QString &value) {
        return value.isEmpty() ? color(i18n("unknown"), u"3;90"_s) : Terminal::cleanLine(value);
    };
    // Green, or yellow with an update to install.
    QString installed = i18n("no");
    if (info.isInstalled) {
        installed = info.installedVersion.isEmpty() ? i18n("yes") : i18n("yes (%1)", shown(info.installedVersion));
        if (info.isUpdateAvailable == true) {
            installed = color(i18n("%1, update available", installed), u"33"_s);
        } else if (info.isUpdateAvailable == false) {
            installed = color(i18n("%1, up to date", installed), u"32"_s);
        } else {
            installed = color(installed, u"32"_s);
        }
    }
    QStringList dependencies;
    for (const QString &dependency : info.dependencies) {
        dependencies << shown(dependency);
    }
    // A value per line: the dependencies, one under another.
    const QList<std::pair<QString, QStringList>> fields{
        {i18n("Name"), {color(shown(info.package.name), u"1"_s)}},
        {i18n("Id"), {shown(info.package.id)}},
        {i18n("Description"), {shown(info.package.description)}},
        {i18n("Source"), {shown(info.package.source)}},
        {i18n("Version"), {shown(info.package.version)}},
        {i18n("Installed"), {installed}},
        {i18n("License"), {shown(info.license)}},
        {i18n("Download size"), {shown(info.downloadSize)}},
        {i18n("Homepage"), {shown(info.homepage)}},
        {i18n("Dependencies"), dependencies.isEmpty() ? QStringList{shown({})} : dependencies},
    };
    qsizetype labelWidth = 0;
    for (const auto &[label, values] : fields) {
        labelWidth = qMax(labelWidth, label.size() + (isTerminal ? 0 : 1));
    }
    QString text;
    for (const auto &[label, values] : fields) {
        text += color((isTerminal ? label : label + u':').leftJustified(labelWidth + 2), u"90"_s) + values.first() + u'\n';
        for (const QString &value : values.mid(1)) {
            text += QString(labelWidth + 2, u' ') + value + u'\n';
        }
    }
    return text;
}
