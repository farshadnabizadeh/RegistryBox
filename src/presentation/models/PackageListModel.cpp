// src/presentation/models/PackageListModel.cpp
#include "presentation/models/PackageListModel.h"

namespace NpmMirror::Presentation {

PackageListModel::PackageListModel(QObject* parent) : QAbstractListModel(parent) {}

int PackageListModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : m_filteredPackages.size();
}

QVariant PackageListModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_filteredPackages.size()) {
        return {};
    }

    const auto& pkg = m_filteredPackages.at(index.row());
    switch (role) {
    case NameRole:             return pkg.name;
    case RequestedVersionRole: return pkg.requestedVersion;
    case ResolvedVersionRole:  return pkg.resolvedVersion;
    case StatusRole:           return Domain::toString(pkg.status);
    case CompressedPathRole:   return pkg.compressedFilePath;
    default:                   return {};
    }
}

QHash<int, QByteArray> PackageListModel::roleNames() const
{
    return {
        {NameRole, "name"},
        {RequestedVersionRole, "requestedVersion"},
        {ResolvedVersionRole, "resolvedVersion"},
        {StatusRole, "status"},
        {CompressedPathRole, "compressedPath"}
    };
}

void PackageListModel::setPackages(QList<Domain::PackageItem> packages)
{
    m_allPackages = std::move(packages);
    applyFilter();
}

void PackageListModel::setFilterQuery(const QString& query)
{
    m_filterQuery = query.trimmed();
    applyFilter();
}

void PackageListModel::applyFilter()
{
    beginResetModel();
    if (m_filterQuery.isEmpty()) {
        m_filteredPackages = m_allPackages;
    } else {
        m_filteredPackages.clear();
        for (const auto& pkg : m_allPackages) {
            if (pkg.name.contains(m_filterQuery, Qt::CaseInsensitive)
                || pkg.resolvedVersion.contains(m_filterQuery, Qt::CaseInsensitive)) {
                m_filteredPackages.append(pkg);
            }
        }
    }
    endResetModel();
}

} // namespace NpmMirror::Presentation
