#pragma once

#include "domain/models/PackageItem.h"
#include "domain/models/RemoteServerConfig.h"
#include <QList>
#include <QString>
#include <optional>

namespace NpmMirror::Domain {

class IPackageRepository {
public:
    virtual ~IPackageRepository() = default;

    virtual void initializeDatabase() = 0;
    virtual void savePackageRecord(const PackageItem& package) = 0;
    virtual void updatePackageStatusAndError(
        const QString& name,
        const QString& version,
        PackageStatus status,
        const QString& errorLog = QString()) = 0;
    virtual std::optional<PackageItem> getCachedPackage(
        const QString& name,
        const QString& version) = 0;
    virtual QList<PackageItem> getAllPackages() = 0;
    virtual int getPackageCount() = 0;

    virtual void saveServerConfig(const RemoteServerConfig& config) = 0;
    virtual std::optional<RemoteServerConfig> getLastServerConfig() = 0;

    virtual void clearPackageRecords() = 0;
    virtual void clearAllTables() = 0;
};

} // namespace NpmMirror::Domain