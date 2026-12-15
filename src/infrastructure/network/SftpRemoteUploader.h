#pragma once

#include "domain/interfaces/IRemoteUploader.h"
#include <QMap>
#include <QString>
#include <utility>

typedef struct _LIBSSH2_SFTP LIBSSH2_SFTP;

namespace NpmMirror::Infrastructure {

class SftpRemoteUploader final : public Domain::IRemoteUploader {
public:
    bool testConnection(const Domain::RemoteServerConfig& config) override;

    QStringList uploadDirectoryFiles(
        const QString& localDirectory,
        const Domain::RemoteServerConfig& config,
        ProgressCallback onProgress = nullptr) override;

    void uploadSingleFile(
        const QString& localFilePath,
        const Domain::RemoteServerConfig& config) override;

private:
    static QString resolveLocalPackagesDir(const QString& localDirectory);
    static std::pair<QString, QString> resolveRemoteBaseAndTarget(const QString& remoteDir);
    static void ensureRemoteDirectory(LIBSSH2_SFTP* sftp, const QString& remoteDir);
    static QMap<QString, qint64> listRemoteFileSizes(LIBSSH2_SFTP* sftp, const QString& remoteDir);
    static void uploadSingleFile(
        LIBSSH2_SFTP* sftp,
        const QString& localFilePath,
        const QString& remoteFilePath);
};

} // namespace NpmMirror::Infrastructure