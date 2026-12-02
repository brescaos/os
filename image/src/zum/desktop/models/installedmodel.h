// What's installed from every used source (listinstalledjob.h), for the Installed
// page (qml/InstalledPage.qml): one list, by name, whatever the source, of
// those whose name or id has filterText and of the kind asked for. Each
// source's job runs in the background once it's declared.
#pragma once

#include "../../lib/jobs/listinstalledjob.h"

#include <QAbstractListModel>
#include <QQmlParserStatus>
#include <QtQml/qqmlregistration.h>

class InstalledModel : public QAbstractListModel, public QQmlParserStatus
{
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
    QML_ELEMENT
    Q_PROPERTY(bool isLoading READ isLoading NOTIFY isLoadingChanged)
    // Why each source that failed did; the others' packages still show.
    Q_PROPERTY(QStringList errorTexts READ errorTexts NOTIFY errorTextsChanged)
    // Shown only those whose name or id has it, without case; all if empty.
    Q_PROPERTY(QString filterText READ filterText WRITE setFilterText NOTIFY filterTextChanged)
    Q_PROPERTY(Kind kind READ kind WRITE setKind NOTIFY kindChanged)

public:
    // Which packages show: apps are Flatpak's, terminal tools Homebrew's.
    enum Kind {
        AllKinds,
        Apps,
        Tools,
    };
    Q_ENUM(Kind)

    enum Role {
        SourceRole = Qt::UserRole + 1,
        PackageIdRole,
        NameRole,
        VersionRole,
        DescriptionRole,
        // Its icon's name in the icon theme (Flatpak exports its apps'
        // under their ids); empty where its source has none.
        IconSourceRole,
    };

    using QAbstractListModel::QAbstractListModel;

    bool isLoading() const;
    QStringList errorTexts() const;
    QString filterText() const;
    void setFilterText(const QString &filterText);
    Kind kind() const;
    void setKind(Kind kind);

    // Runs jobs, which delete themselves, and shows what each finds as it
    // finishes: componentComplete() does it with the used sources'.
    void load(const QList<ListInstalledJob *> &jobs);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void classBegin() override;
    void componentComplete() override;

Q_SIGNALS:
    void isLoadingChanged();
    void errorTextsChanged();
    void filterTextChanged();
    void kindChanged();

private:
    // Fills the rows again from every package found, after one of them changed.
    void updateRows();

    int m_runningJobs = 0;
    QStringList m_errorTexts;
    QString m_filterText;
    Kind m_kind = AllKinds;
    // Every package found, by name.
    QList<SearchResult> m_packages;
    // Those shown.
    QList<SearchResult> m_rows;
};
