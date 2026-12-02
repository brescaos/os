// The featured packages (listfeaturedjob.h) of one source, for the Explore page's
// cards (qml/PackageCard.qml): set its source and its job runs in the
// background, if the source is used.
#pragma once

#include "../../lib/jobs/listfeaturedjob.h"

#include <QAbstractListModel>
#include <QPointer>
#include <QtQml/qqmlregistration.h>

class FeaturedModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    // brew or flatpak; set once.
    Q_PROPERTY(QString source READ source WRITE setSource NOTIFY sourceChanged)
    // Whether the source is enabled (zum source enable) and, Homebrew,
    // installed: else nothing runs, and the page hides its cards.
    Q_PROPERTY(bool isSourceUsed READ isSourceUsed NOTIFY sourceChanged)
    Q_PROPERTY(bool isLoading READ isLoading NOTIFY isLoadingChanged)
    // Why the job failed; empty if it didn't.
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)

public:
    enum Role {
        PackageIdRole = Qt::UserRole + 1,
        NameRole,
        DescriptionRole,
        // A file: URL of its icon; empty where its source has none.
        IconSourceRole,
        IsInstalledRole,
    };

    using QAbstractListModel::QAbstractListModel;

    QString source() const;
    void setSource(const QString &source);
    bool isSourceUsed() const;
    bool isLoading() const;
    QString errorText() const;

    // Runs job, which deletes itself, and shows what it finds: setSource()
    // does it with the source's on the system.
    void load(ListFeaturedJob *job);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

Q_SIGNALS:
    void sourceChanged();
    void isLoadingChanged();
    void errorTextChanged();

private:
    QString m_source;
    QPointer<ListFeaturedJob> m_job;
    QList<FeaturedPackage> m_packages;
    QString m_errorText;
};
