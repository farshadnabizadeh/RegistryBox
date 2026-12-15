#include "application/MirrorWorkflowCoordinator.h"

#include <QFile>
#include <QFuture>
#include <QMap>
#include <QThread>
#include <QThreadPool>
#include <QtConcurrent>
#include <algorithm>
#include <atomic>
#include <exception>
#include <mutex>
#include <stdexcept>

namespace NpmMirror::Application {

MirrorWorkflowCoordinator::MirrorWorkflowCoordinator(
    Domain::IManifestProcessor& manifestProcessor,
    Domain::IPackageDownloader& downloader,
    Domain::ICompressionService& compressor,
    Domain::IPackageRepository& repository,
    Domain::IRemoteUploader& uploader,
    Domain::IDependencyTreeResolver* treeResolver)
    : m_manifestProcessor(manifestProcessor)
    , m_downloader(downloader)
    , m_compressor(compressor)
    , m_repository(repository)
    , m_uploader(uploader)
    , m_treeResolver(treeResolver)
{
}

QStringList MirrorWorkflowCoordinator::processAndSyncPackages(
    const QStringList& manifestPaths,
    const QString& outputDirectory,
    const ProgressCallback& onProgress)
{
    QList<Domain::PackageManifest> manifests;
    manifests.reserve(manifestPaths.size());
    for (const QString& path : manifestPaths) {
        manifests.append(m_manifestProcessor.parseManifest(path));
    }

    if (onProgress) {
        onProgress(QStringLiteral("Resolving full transitive dependency tree..."), 5.0);
    }

    const QList<Domain::PackageItem> uniquePackages = m_treeResolver
        ? m_treeResolver->resolveTransitiveDependencies(manifests, outputDirectory)
        : m_manifestProcessor.extractUniquePackages(manifests);

    const int totalCount = uniquePackages.size();
    if (totalCount == 0) {
        return {};
    }

    QList<Domain::PackageItem> packagesToProcess;
    QMap<QString, QString> resolvedVersions;
    int cachedCount = 0;

    for (const auto& pkg : uniquePackages) {
        const QString lookupVersion =
            pkg.resolvedVersion.isEmpty() ? pkg.requestedVersion : pkg.resolvedVersion;
        if (auto cached = m_repository.getCachedPackage(pkg.name, lookupVersion)) {
            resolvedVersions.insert(pkg.name, cached->resolvedVersion);
            ++cachedCount;
        } else {
            packagesToProcess.append(pkg);
        }
    }

    std::atomic<int> completedCount{cachedCount};

    if (onProgress) {
        onProgress(
            QStringLiteral("Cache verified: %1 cached, %2 to download & compress...")
                .arg(cachedCount)
                .arg(packagesToProcess.size()),
            10.0);
    }

    if (!packagesToProcess.isEmpty()) {
        QThreadPool pool;
        const int cores = std::max(4, QThread::idealThreadCount() * 2);
        pool.setMaxThreadCount(std::min(12, cores));

        std::mutex stateMutex;
        QList<QFuture<void>> futures;
        futures.reserve(packagesToProcess.size());

        for (const auto& pkg : packagesToProcess) {
            futures.append(QtConcurrent::run(&pool, [&, pkg]() {
                Domain::PackageItem resultItem = pkg;
                try {
                    resultItem = m_downloader.resolveAndDownload(pkg, outputDirectory);
                    resultItem.compressedFilePath =
                        m_compressor.compressFile(resultItem.localFilePath, outputDirectory);
                    resultItem.status = Domain::PackageStatus::Completed;
                    resultItem.errorLog.clear();
                    m_repository.savePackageRecord(resultItem);
                } catch (const std::exception& ex) {
                    resultItem.status = Domain::PackageStatus::Failed;
                    resultItem.errorLog = QString::fromUtf8(ex.what());
                    m_repository.savePackageRecord(resultItem);
                } catch (...) {
                    resultItem.status = Domain::PackageStatus::Failed;
                    resultItem.errorLog = QStringLiteral("Unknown error occurred during download or compression.");
                    m_repository.savePackageRecord(resultItem);
                }

                const int done = ++completedCount;
                const double percent = 10.0 + (static_cast<double>(done) / totalCount) * 85.0;

                {
                    std::scoped_lock lock(stateMutex);
                    if (!resultItem.resolvedVersion.isEmpty()) {
                        resolvedVersions.insert(resultItem.name, resultItem.resolvedVersion);
                    }
                    if (onProgress) {
                        const QString displayVer = resultItem.resolvedVersion.isEmpty()
                            ? resultItem.requestedVersion
                            : resultItem.resolvedVersion;
                        onProgress(
                            QStringLiteral("[%1/%2] Processed %3@%4")
                                .arg(done)
                                .arg(totalCount)
                                .arg(resultItem.name, displayVer),
                            percent);
                    }
                }
            }));
        }

        for (auto& f : futures) {
            f.waitForFinished();
        }
    }

    QStringList generatedManifests;
    generatedManifests.reserve(manifests.size());
    for (const auto& manifest : manifests) {
        generatedManifests.append(
            m_manifestProcessor.generateUpdatedManifest(manifest, resolvedVersions, outputDirectory));
    }

    if (onProgress) {
        onProgress(
            QStringLiteral("Build Complete: %1 total packages processed and compressed.")
                .arg(totalCount),
            100.0);
    }

    return generatedManifests;
}

QStringList MirrorWorkflowCoordinator::deployToRemoteServer(
    const QString& outputDirectory,
    const Domain::RemoteServerConfig& config,
    const Domain::IRemoteUploader::ProgressCallback& onProgress)
{
    m_repository.saveServerConfig(config);
    return m_uploader.uploadDirectoryFiles(outputDirectory, config, onProgress);
}

Domain::PackageItem MirrorWorkflowCoordinator::redeploySinglePackage(
    const QString& name,
    const QString& version,
    const QString& outputDirectory)
{
    Domain::PackageItem target;
    target.name = name;
    target.requestedVersion = version;
    target.resolvedVersion = version;

    // Look up existing record to preserve URLs/paths if available
    const auto allPackages = m_repository.getAllPackages();
    for (const auto& pkg : allPackages) {
        if (pkg.name == name && (pkg.resolvedVersion == version || pkg.requestedVersion == version)) {
            target = pkg;
            break;
        }
    }

    const QString dbVersion = target.resolvedVersion.isEmpty() ? version : target.resolvedVersion;

    try {
        // 1. Ensure the compressed file exists locally; if missing/failed, download & compress it
        if (target.compressedFilePath.isEmpty() || !QFile::exists(target.compressedFilePath)) {
            target = m_downloader.resolveAndDownload(target, outputDirectory);
            target.compressedFilePath =
                m_compressor.compressFile(target.localFilePath, outputDirectory);
        }

        // 2. Upload the single archive to the configured SFTP server
        const auto serverConfig = m_repository.getLastServerConfig();
        if (!serverConfig.has_value()) {
            throw std::runtime_error("No remote server configuration saved. Configure SFTP in Deploy first.");
        }

        m_uploader.uploadSingleFile(target.compressedFilePath, *serverConfig);

        // 3. Mark completed and clear previous error log
        target.status = Domain::PackageStatus::Completed;
        target.errorLog.clear();
        m_repository.savePackageRecord(target);
    } catch (const std::exception& ex) {
        target.status = Domain::PackageStatus::Failed;
        target.errorLog = QString::fromUtf8(ex.what());
        m_repository.updatePackageStatusAndError(name, dbVersion, Domain::PackageStatus::Failed, target.errorLog);
    } catch (...) {
        target.status = Domain::PackageStatus::Failed;
        target.errorLog = QStringLiteral("Unknown error occurred during package re-deployment.");
        m_repository.updatePackageStatusAndError(name, dbVersion, Domain::PackageStatus::Failed, target.errorLog);
    }

    return target;
}

} // namespace NpmMirror::Application