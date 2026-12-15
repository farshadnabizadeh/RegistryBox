#include "infrastructure/network/SftpRemoteUploader.h"

#include <libssh2.h>
#include <libssh2_sftp.h>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTcpSocket>
#include <algorithm>
#include <memory>
#include <stdexcept>

namespace NpmMirror::Infrastructure {

namespace {

struct SshContext {
    QTcpSocket socket;
    std::unique_ptr<LIBSSH2_SESSION, decltype(&libssh2_session_free)> session{
        nullptr, &libssh2_session_free};

    ~SshContext()
    {
        if (session) {
            libssh2_session_disconnect(session.get(), "Normal Shutdown");
        }
    }
};

std::unique_ptr<SshContext> connectAndAuth(const Domain::RemoteServerConfig& config)
{
    static const int initRc = libssh2_init(0);
    if (initRc != 0) {
        throw std::runtime_error("Failed to initialize libssh2");
    }

    auto ctx = std::make_unique<SshContext>();
    ctx->socket.connectToHost(config.host, config.port);
    if (!ctx->socket.waitForConnected(30'000)) {
        throw std::runtime_error(
            QStringLiteral("TCP connection failed: %1").arg(ctx->socket.errorString()).toStdString());
    }

    ctx->session.reset(libssh2_session_init());
    if (!ctx->session) {
        throw std::runtime_error("Failed to create libssh2 session");
    }

    libssh2_session_set_blocking(ctx->session.get(), 1);
    libssh2_session_set_timeout(ctx->session.get(), 30'000);

    if (libssh2_session_handshake(
            ctx->session.get(),
            static_cast<libssh2_socket_t>(ctx->socket.socketDescriptor())) != 0) {
        throw std::runtime_error("SSH handshake failed");
    }

    const QByteArray userUtf8 = config.username.toUtf8();
    const QByteArray passUtf8 = config.password.toUtf8();
    if (libssh2_userauth_password(
            ctx->session.get(), userUtf8.constData(), passUtf8.constData()) != 0) {
        throw std::runtime_error("SSH password authentication failed");
    }

    return ctx;
}

using SftpPtr = std::unique_ptr<LIBSSH2_SFTP, decltype(&libssh2_sftp_shutdown)>;
using SftpHandlePtr = std::unique_ptr<LIBSSH2_SFTP_HANDLE, decltype(&libssh2_sftp_close_handle)>;

SftpPtr openSftp(LIBSSH2_SESSION* session)
{
    SftpPtr sftp(libssh2_sftp_init(session), &libssh2_sftp_shutdown);
    if (!sftp) {
        throw std::runtime_error("Unable to initialize SFTP subsystem");
    }
    return sftp;
}

} // namespace

bool SftpRemoteUploader::testConnection(const Domain::RemoteServerConfig& config)
{
    auto ctx = connectAndAuth(config);
    return ctx != nullptr;
}

QStringList SftpRemoteUploader::uploadDirectoryFiles(
    const QString& localDirectory,
    const Domain::RemoteServerConfig& config,
    ProgressCallback onProgress)
{
    const QString compressedDir = resolveLocalPackagesDir(localDirectory);
    QDir dir(compressedDir);
    QStringList filesToUpload = dir.entryList({QStringLiteral("*.br")}, QDir::Files, QDir::Name);

    if (filesToUpload.isEmpty()) {
        return {};
    }

    const auto [remoteBaseDir, targetRemoteDir] = resolveRemoteBaseAndTarget(config.remoteDirectory);
    Q_UNUSED(remoteBaseDir)

    auto ctx = connectAndAuth(config);
    auto sftp = openSftp(ctx->session.get());

    ensureRemoteDirectory(sftp.get(), targetRemoteDir);
    const QMap<QString, qint64> existingRemote = listRemoteFileSizes(sftp.get(), targetRemoteDir);

    QStringList uploaded;
    const int total = filesToUpload.size();

    for (int i = 0; i < total; ++i) {
        const QString& fileName = filesToUpload.at(i);
        const QString localPath = dir.filePath(fileName);
        const QString remotePath = QStringLiteral("%1/%2").arg(targetRemoteDir, fileName);
        const qint64 localSize = QFileInfo(localPath).size();

        const bool alreadySynced = existingRemote.contains(fileName)
            && existingRemote.value(fileName) == localSize;

        if (!alreadySynced) {
            uploadSingleFile(sftp.get(), localPath, remotePath);
            uploaded.append(fileName);
        }

        if (onProgress) {
            const double pct = (static_cast<double>(i + 1) / static_cast<double>(total)) * 100.0;
            onProgress(fileName, pct);
        }
    }

    return uploaded;
}

void SftpRemoteUploader::uploadSingleFile(
    const QString& localFilePath,
    const Domain::RemoteServerConfig& config)
{
    const QFileInfo fileInfo(localFilePath);
    if (!fileInfo.exists() || !fileInfo.isFile()) {
        throw std::runtime_error(
            QStringLiteral("Local file does not exist: %1").arg(localFilePath).toStdString());
    }

    const auto [remoteBaseDir, targetRemoteDir] = resolveRemoteBaseAndTarget(config.remoteDirectory);
    Q_UNUSED(remoteBaseDir)

    auto ctx = connectAndAuth(config);
    auto sftp = openSftp(ctx->session.get());

    ensureRemoteDirectory(sftp.get(), targetRemoteDir);
    const QString remotePath = QStringLiteral("%1/%2").arg(targetRemoteDir, fileInfo.fileName());
    uploadSingleFile(sftp.get(), localFilePath, remotePath);
}

QString SftpRemoteUploader::resolveLocalPackagesDir(const QString& localDirectory)
{
    if (localDirectory.isEmpty()) {
        throw std::invalid_argument("Local mirror directory must be specified.");
    }

    QDir rootDir(localDirectory);
    if (rootDir.exists() && !rootDir.entryList({QStringLiteral("*.br")}, QDir::Files).isEmpty()) {
        return localDirectory;
    }

    const QString subDirPath = rootDir.filePath(QStringLiteral("compressedPackages"));
    QDir subDir(subDirPath);
    if (subDir.exists() && !subDir.entryList({QStringLiteral("*.br")}, QDir::Files).isEmpty()) {
        return subDirPath;
    }

    throw std::runtime_error(
        QStringLiteral("No compressed packages (*.br) found in '%1' or its 'compressedPackages' subfolder.")
            .arg(localDirectory).toStdString());
}

std::pair<QString, QString> SftpRemoteUploader::resolveRemoteBaseAndTarget(const QString& remoteDir)
{
    QString cleaned = remoteDir.trimmed();
    while (cleaned.endsWith(QLatin1Char('/')) && cleaned.size() > 1) {
        cleaned.chop(1);
    }

    if (cleaned.isEmpty() || cleaned == QStringLiteral("/")) {
        return {QStringLiteral("/"), QStringLiteral("/compressedPackages")};
    }

    const QString suffix = QStringLiteral("/compressedPackages");
    if (cleaned.endsWith(suffix)) {
        QString base = cleaned.left(cleaned.size() - suffix.size());
        return {base.isEmpty() ? QStringLiteral("/") : base, cleaned};
    }

    return {cleaned, QStringLiteral("%1/compressedPackages").arg(cleaned)};
}

void SftpRemoteUploader::ensureRemoteDirectory(LIBSSH2_SFTP* sftp, const QString& remoteDir)
{
    const QStringList parts = remoteDir.split(QLatin1Char('/'), Qt::SkipEmptyParts);
    QString currentPath = remoteDir.startsWith(QLatin1Char('/')) ? QStringLiteral("/") : QString{};

    for (const QString& part : parts) {
        if (!currentPath.endsWith(QLatin1Char('/')) && !currentPath.isEmpty()) {
            currentPath += QLatin1Char('/');
        }
        currentPath += part;

        const QByteArray utf8Path = currentPath.toUtf8();
        LIBSSH2_SFTP_ATTRIBUTES attrs{};
        if (libssh2_sftp_stat(sftp, utf8Path.constData(), &attrs) != 0) {
            libssh2_sftp_mkdir(
                sftp,
                utf8Path.constData(),
                LIBSSH2_SFTP_S_IRWXU | LIBSSH2_SFTP_S_IRGRP | LIBSSH2_SFTP_S_IXGRP
                    | LIBSSH2_SFTP_S_IROTH | LIBSSH2_SFTP_S_IXOTH);
        }
    }
}

QMap<QString, qint64> SftpRemoteUploader::listRemoteFileSizes(
    LIBSSH2_SFTP* sftp,
    const QString& remoteDir)
{
    QMap<QString, qint64> result;
    const QByteArray dirUtf8 = remoteDir.toUtf8();
    SftpHandlePtr handle(libssh2_sftp_opendir(sftp, dirUtf8.constData()), &libssh2_sftp_close_handle);
    if (!handle) {
        return result;
    }

    char nameBuf[512];
    LIBSSH2_SFTP_ATTRIBUTES attrs{};
    while (libssh2_sftp_readdir(handle.get(), nameBuf, sizeof(nameBuf), &attrs) > 0) {
        const QString name = QString::fromUtf8(nameBuf);
        if (name != QStringLiteral(".") && name != QStringLiteral("..")) {
            result.insert(name, static_cast<qint64>(attrs.filesize));
        }
    }
    return result;
}

void SftpRemoteUploader::uploadSingleFile(
    LIBSSH2_SFTP* sftp,
    const QString& localFilePath,
    const QString& remoteFilePath)
{
    QFile localFile(localFilePath);
    if (!localFile.open(QIODevice::ReadOnly)) {
        throw std::runtime_error(
            QStringLiteral("Cannot open local file for upload: %1").arg(localFilePath).toStdString());
    }

    const QByteArray remoteUtf8 = remoteFilePath.toUtf8();
    SftpHandlePtr remoteHandle(
        libssh2_sftp_open(
            sftp,
            remoteUtf8.constData(),
            LIBSSH2_FXF_WRITE | LIBSSH2_FXF_CREAT | LIBSSH2_FXF_TRUNC,
            LIBSSH2_SFTP_S_IRUSR | LIBSSH2_SFTP_S_IWUSR | LIBSSH2_SFTP_S_IRGRP | LIBSSH2_SFTP_S_IROTH),
        &libssh2_sftp_close_handle);

    if (!remoteHandle) {
        throw std::runtime_error(
            QStringLiteral("Failed to open remote SFTP file: %1").arg(remoteFilePath).toStdString());
    }

    char buffer[32 * 1024];
    while (!localFile.atEnd()) {
        const qint64 bytesRead = localFile.read(buffer, sizeof(buffer));
        if (bytesRead <= 0) {
            break;
        }
        const char* ptr = buffer;
        qint64 remaining = bytesRead;
        while (remaining > 0) {
            const ssize_t written = libssh2_sftp_write(
                remoteHandle.get(), ptr, static_cast<size_t>(remaining));
            if (written < 0) {
                throw std::runtime_error("SFTP write error during upload");
            }
            ptr += written;
            remaining -= written;
        }
    }
}

} // namespace NpmMirror::Infrastructure