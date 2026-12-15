#pragma once

#include "domain/models/RemoteServerConfig.h"
#include <QString>
#include <QStringList>
#include <functional>

namespace NpmMirror::Domain {

class IRemoteUploader {
public:
    using ProgressCallback = std::function<void(const QString& fileName, double progress)>;

    virtual ~IRemoteUploader() = default;

    virtual bool testConnection(const RemoteServerConfig& config) = 0;

    virtual QStringList uploadDirectoryFiles(
        const QString& localDirectory,
        const RemoteServerConfig& config,
        ProgressCallback onProgress = nullptr) = 0;

    virtual void uploadSingleFile(
        const QString& localFilePath,
        const RemoteServerConfig& config) = 0;
};

} // namespace NpmMirror::Domain