#pragma once

#include "domain/interfaces/ICompressionService.h"
#include "domain/interfaces/IDependencyTreeResolver.h"
#include "domain/interfaces/IManifestProcessor.h"
#include "domain/interfaces/IPackageDownloader.h"
#include "domain/interfaces/IPackageRepository.h"
#include "domain/interfaces/IRemoteUploader.h"
#include <QStringList>
#include <functional>

namespace NpmMirror::Application {

class MirrorWorkflowCoordinator {
public:
    using ProgressCallback = std::function<void(const QString& message, double percent)>;

    MirrorWorkflowCoordinator(
        Domain::IManifestProcessor& manifestProcessor,
        Domain::IPackageDownloader& downloader,
        Domain::ICompressionService& compressor,
        Domain::IPackageRepository& repository,
        Domain::IRemoteUploader& uploader,
        Domain::IDependencyTreeResolver* treeResolver = nullptr);

    QStringList processAndSyncPackages(
        const QStringList& manifestPaths,
        const QString& outputDirectory,
        const ProgressCallback& onProgress = nullptr);

    QStringList deployToRemoteServer(
        const QString& outputDirectory,
        const Domain::RemoteServerConfig& config,
        const Domain::IRemoteUploader::ProgressCallback& onProgress = nullptr);

    Domain::PackageItem redeploySinglePackage(
        const QString& name,
        const QString& version,
        const QString& outputDirectory);

private:
    Domain::IManifestProcessor& m_manifestProcessor;
    Domain::IPackageDownloader& m_downloader;
    Domain::ICompressionService& m_compressor;
    Domain::IPackageRepository& m_repository;
    Domain::IRemoteUploader& m_uploader;
    Domain::IDependencyTreeResolver* m_treeResolver;
};

} // namespace NpmMirror::Application