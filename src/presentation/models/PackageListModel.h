// src/presentation/models/PackageListModel.h
#pragma once

#include "domain/models/PackageItem.h"
#include <QAbstractListModel>
#include <QList>

namespace NpmMirror::Presentation {

class PackageListModel final : public QAbstractListModel {
    Q_OBJECT

public:
    enum Roles {
        NameRole = Qt::UserRole + 1,
        RequestedVersionRole,
        ResolvedVersionRole,
        StatusRole,
        CompressedPathRole
    };

    explicit PackageListModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setPackages(QList<Domain::PackageItem> packages);
    Q_INVOKABLE void setFilterQuery(const QString& query);

private:
    void applyFilter();

    QList<Domain::PackageItem> m_allPackages;
    QList<Domain::PackageItem> m_filteredPackages;
    QString m_filterQuery;
};

} // namespace NpmMirror::Presentation
