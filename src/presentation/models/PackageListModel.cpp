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
    case ErrorLogRole:         return pkg.errorLog;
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
        {CompressedPathRole, "compressedPath"},
        {ErrorLogRole, "errorLog"}
    };
}

void PackageListModel::setPackages(QList<Domain::PackageItem> packages)
{
    m_allPackages = std::move(packages);
    applyFilter();
}

void PackageListModel::updatePackage(const Domain::PackageItem& updated)
{
    for (int i = 0; i < m_allPackages.size(); ++i) {
        if (m_allPackages[i].name == updated.name
            && (m_allPackages[i].resolvedVersion == updated.resolvedVersion
                || m_allPackages[i].requestedVersion == updated.requestedVersion)) {
            m_allPackages[i] = updated;
            break;
        }
    }

    applyFilter();
}

void PackageListModel::setFilterQuery(const QString& query)
{
    m_filterQuery = query.trimmed();
    applyFilter();
}

void PackageListModel::setStatusFilter(const QString& status)
{
    const QString normalized = status.trimmed().toLower();
    m_statusFilter = normalized.isEmpty() ? QStringLiteral("all") : normalized;
    applyFilter();
}

void PackageListModel::applyFilter()
{
    beginResetModel();
    m_filteredPackages.clear();

    for (const auto& pkg : m_allPackages) {
        const QString statusStr = Domain::toString(pkg.status);

        const bool matchesStatus =
            (m_statusFilter == QStringLiteral("all"))
            || (statusStr.compare(m_statusFilter, Qt::CaseInsensitive) == 0);

        const bool matchesText =
            m_filterQuery.isEmpty()
            || pkg.name.contains(m_filterQuery, Qt::CaseInsensitive)
            || pkg.resolvedVersion.contains(m_filterQuery, Qt::CaseInsensitive)
            || statusStr.contains(m_filterQuery, Qt::CaseInsensitive);

        if (matchesStatus && matchesText) {
            m_filteredPackages.append(pkg);
        }
    }
    endResetModel();
}

} // namespace NpmMirror::Presentation