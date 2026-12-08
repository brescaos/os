#include "sources.h"

#include "brew/brewsource.h"
#include "flatpak/flatpaksource.h"

const QList<const Source *> &Sources::all()
{
    static const BrewSource brew;
    static const FlatpakSource flatpak;
    static const QList<const Source *> sources{&brew, &flatpak};
    return sources;
}

const Source *Sources::find(const QString &id)
{
    for (const Source *source : all()) {
        if (source->id() == id) {
            return source;
        }
    }
    return nullptr;
}

QList<const Source *> Sources::used()
{
    QList<const Source *> used;
    for (const Source *source : all()) {
        if (source->isUsed()) {
            used << source;
        }
    }
    return used;
}
