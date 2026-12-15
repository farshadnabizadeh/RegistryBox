#pragma once

#include "domain/interfaces/IPackageRepository.h"
#include <QString>
#include <mutex>

class QSqlQuery;

namespace NpmMirror::Infrastructure {

class SqlitePackageRepository final : public Domain::IPackageRepository {
public:
    explicit SqlitePackageRepository(QString databasePath = QStringLiteral("npmMirrorCache.db"));

    void initializeDatabase() override;
    void savePackageRecord(const Domain::PackageItem& package) override;
    void updatePackageStatusAndError(
        const QString& name,
        const QString& version,
        Domain::PackageStatus status,
        const QString& errorLog = QString()) override;
    std::optional<Domain::PackageItem> getCachedPackage(
        const QString& name,
        const QString& version) override;
    QList<Domain::PackageItem> getAllPackages() override;
    int getPackageCount() override;

    void saveServerConfig(const Domain::RemoteServerConfig& config) override;
    std::optional<Domain::RemoteServerConfig> getLastServerConfig() override;

    void clearPackageRecords() override;
    void clearAllTables() override;

private:
    QString m_databasePath;
    std::mutex m_dbMutex;

    template <typename Func>
    auto withConnection(Func&& fn);

    static Domain::PackageItem mapRowToPackage(const QSqlQuery& query);
    static void execOrThrow(QSqlQuery& query, const QString& context);
};

} // namespace NpmMirror::Infrastructure