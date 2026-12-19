#include "infrastructure/persistence/SqlitePackageRepository.h"

#include <QFile>
#include <QFileInfo>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>
#include <QVariant>
#include <stdexcept>

namespace NpmMirror::Infrastructure {

SqlitePackageRepository::SqlitePackageRepository(QString databasePath)
    : m_databasePath(QFileInfo(databasePath).absoluteFilePath())
{
    initializeDatabase();
}

template <typename Func>
auto SqlitePackageRepository::withConnection(Func&& fn)
{
    std::scoped_lock lock(m_dbMutex);
    const QString connName = QUuid::createUuid().toString(QUuid::WithoutBraces);

    auto invoke = [&]() {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connName);
        db.setDatabaseName(m_databasePath);
        db.setConnectOptions(QStringLiteral("QSQLITE_BUSY_TIMEOUT=60000"));
        if (!db.open()) {
            throw std::runtime_error(
                QStringLiteral("Failed to open SQLite DB: %1")
                    .arg(db.lastError().text()).toStdString());
        }
        return fn(db);
    };

    if constexpr (std::is_void_v<decltype(invoke())>) {
        invoke();
        QSqlDatabase::removeDatabase(connName);
    } else {
        auto result = invoke();
        QSqlDatabase::removeDatabase(connName);
        return result;
    }
}

void SqlitePackageRepository::execOrThrow(QSqlQuery& query, const QString& context)
{
    if (!query.exec()) {
        throw std::runtime_error(
            QStringLiteral("%1: %2").arg(context, query.lastError().text()).toStdString());
    }
}

Domain::PackageItem SqlitePackageRepository::mapRowToPackage(const QSqlQuery& query)
{
    return Domain::PackageItem{
        .name = query.value(0).toString(),
        .requestedVersion = query.value(1).toString(),
        .resolvedVersion = query.value(2).toString(),
        .tarballUrl = query.value(3).toString(),
        .localFilePath = query.value(4).toString(),
        .compressedFilePath = query.value(5).toString(),
        .status = Domain::packageStatusFromString(query.value(6).toString()),
        .errorLog = query.value(7).toString()
    };
}

void SqlitePackageRepository::initializeDatabase()
{
    withConnection([](QSqlDatabase& db) {
        QSqlQuery q(db);
        q.prepare(QStringLiteral(
            "CREATE TABLE IF NOT EXISTS packages ("
            "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "  name TEXT NOT NULL,"
            "  requestedVersion TEXT NOT NULL,"
            "  resolvedVersion TEXT NOT NULL,"
            "  tarballUrl TEXT,"
            "  localFilePath TEXT,"
            "  compressedFilePath TEXT,"
            "  status TEXT,"
            "  errorLog TEXT DEFAULT '',"
            "  UNIQUE(name, resolvedVersion)"
            ")"));
        execOrThrow(q, QStringLiteral("Create packages table"));

        // Safe migration for existing databases created before errorLog existed
        QSqlQuery alterQuery(db);
        alterQuery.exec(QStringLiteral("ALTER TABLE packages ADD COLUMN errorLog TEXT DEFAULT ''"));

        q.prepare(QStringLiteral(
            "CREATE TABLE IF NOT EXISTS serverConfigs ("
            "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "  host TEXT NOT NULL,"
            "  port INTEGER NOT NULL,"
            "  username TEXT NOT NULL,"
            "  password TEXT NOT NULL,"
            "  remoteDirectory TEXT NOT NULL"
            ")"));
        execOrThrow(q, QStringLiteral("Create serverConfigs table"));
    });
}

void SqlitePackageRepository::savePackageRecord(const Domain::PackageItem& package)
{
    withConnection([&](QSqlDatabase& db) {
        QSqlQuery q(db);
        q.prepare(QStringLiteral(
            "INSERT OR REPLACE INTO packages ("
            "  name, requestedVersion, resolvedVersion, tarballUrl,"
            "  localFilePath, compressedFilePath, status, errorLog"
            ") VALUES (?, ?, ?, ?, ?, ?, ?, ?)"));
        q.addBindValue(package.name);
        q.addBindValue(package.requestedVersion);
        q.addBindValue(package.resolvedVersion);
        q.addBindValue(package.tarballUrl);
        q.addBindValue(package.localFilePath);
        q.addBindValue(package.compressedFilePath);
        q.addBindValue(Domain::toString(package.status));
        q.addBindValue(package.errorLog);
        execOrThrow(q, QStringLiteral("Save package record"));
    });
}

void SqlitePackageRepository::updatePackageStatusAndError(
    const QString& name,
    const QString& version,
    Domain::PackageStatus status,
    const QString& errorLog)
{
    withConnection([&](QSqlDatabase& db) {
        QSqlQuery q(db);
        q.prepare(QStringLiteral(
            "UPDATE packages SET status = ?, errorLog = ? "
            "WHERE name = ? AND resolvedVersion = ?"));
        q.addBindValue(Domain::toString(status));
        q.addBindValue(errorLog);
        q.addBindValue(name);
        q.addBindValue(version);
        execOrThrow(q, QStringLiteral("Update package status and error"));
    });
}

std::optional<Domain::PackageItem> SqlitePackageRepository::getCachedPackage(
    const QString& name,
    const QString& version)
{
    return withConnection([&](QSqlDatabase& db) -> std::optional<Domain::PackageItem> {
        QSqlQuery q(db);
        q.prepare(QStringLiteral(
            "SELECT name, requestedVersion, resolvedVersion, tarballUrl,"
            "       localFilePath, compressedFilePath, status, errorLog "
            "FROM packages "
            "WHERE name = ? AND resolvedVersion = ? AND status = 'completed'"));
        q.addBindValue(name);
        q.addBindValue(version);
        execOrThrow(q, QStringLiteral("Get cached package"));

        if (!q.next()) {
            return std::nullopt;
        }

        Domain::PackageItem item = mapRowToPackage(q);
        if (!item.compressedFilePath.isEmpty() && QFile::exists(item.compressedFilePath)) {
            return item;
        }
        return std::nullopt;
    });
}

QList<Domain::PackageItem> SqlitePackageRepository::getAllPackages()
{
    return withConnection([](QSqlDatabase& db) {
        QList<Domain::PackageItem> items;
        QSqlQuery q(db);
        q.prepare(QStringLiteral(
            "SELECT name, requestedVersion, resolvedVersion, tarballUrl,"
            "       localFilePath, compressedFilePath, status, errorLog "
            "FROM packages ORDER BY id DESC"));
        execOrThrow(q, QStringLiteral("Get all packages"));

        while (q.next()) {
            items.append(mapRowToPackage(q));
        }
        return items;
    });
}

int SqlitePackageRepository::getPackageCount()
{
    return withConnection([](QSqlDatabase& db) {
        QSqlQuery q(db);
        q.prepare(QStringLiteral("SELECT COUNT(*) FROM packages"));
        execOrThrow(q, QStringLiteral("Get package count"));
        return q.next() ? q.value(0).toInt() : 0;
    });
}

void SqlitePackageRepository::saveServerConfig(const Domain::RemoteServerConfig& config)
{
    withConnection([&](QSqlDatabase& db) {
        QSqlQuery q(db);
        q.prepare(QStringLiteral("DELETE FROM serverConfigs"));
        execOrThrow(q, QStringLiteral("Clear serverConfigs"));

        q.prepare(QStringLiteral(
            "INSERT INTO serverConfigs (host, port, username, password, remoteDirectory) "
            "VALUES (?, ?, ?, ?, ?)"));
        q.addBindValue(config.host);
        q.addBindValue(static_cast<int>(config.port));
        q.addBindValue(config.username);
        q.addBindValue(config.password);
        q.addBindValue(config.remoteDirectory);
        execOrThrow(q, QStringLiteral("Save serverConfig"));
    });
}

std::optional<Domain::RemoteServerConfig> SqlitePackageRepository::getLastServerConfig()
{
    return withConnection([](QSqlDatabase& db) -> std::optional<Domain::RemoteServerConfig> {
        QSqlQuery q(db);
        q.prepare(QStringLiteral(
            "SELECT host, port, username, password, remoteDirectory "
            "FROM serverConfigs ORDER BY id DESC LIMIT 1"));
        execOrThrow(q, QStringLiteral("Get last serverConfig"));

        if (!q.next()) {
            return std::nullopt;
        }

        return Domain::RemoteServerConfig{
            .host = q.value(0).toString(),
            .port = static_cast<quint16>(q.value(1).toInt()),
            .username = q.value(2).toString(),
            .password = q.value(3).toString(),
            .remoteDirectory = q.value(4).toString()
        };
    });
}

void SqlitePackageRepository::clearPackageRecords()
{
    clearAllTables();
}

void SqlitePackageRepository::clearAllTables()
{
    withConnection([](QSqlDatabase& db) {
        QSqlQuery q(db);
        q.exec(QStringLiteral("DELETE FROM packages"));
        q.exec(QStringLiteral("DELETE FROM serverConfigs"));
        q.exec(QStringLiteral("DELETE FROM sqlite_sequence"));
        q.exec(QStringLiteral("VACUUM"));
    });
}

} // namespace NpmMirror::Infrastructure