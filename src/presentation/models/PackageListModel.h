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
        CompressedPathRole,
        ErrorLogRole
    };

    explicit PackageListModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setPackages(QList<Domain::PackageItem> packages);
    void updatePackage(const Domain::PackageItem& updated);
    Q_INVOKABLE void setFilterQuery(const QString& query);
    Q_INVOKABLE void setStatusFilter(const QString& status);

private:
    void applyFilter();

    QList<Domain::PackageItem> m_allPackages;
    QList<Domain::PackageItem> m_filteredPackages;
    QString m_filterQuery;
    QString m_statusFilter = QStringLiteral("all");
};

} // namespace NpmMirror::Presentation