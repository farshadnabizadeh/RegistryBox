#include "infrastructure/npm/NpmPackageDownloader.h"

#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>
#include <stdexcept>

namespace NpmMirror::Infrastructure {

NpmPackageDownloader::NpmPackageDownloader(QString registryBaseUrl, int maxRetries)
    : m_registryBaseUrl(std::move(registryBaseUrl))
    , m_maxRetries(maxRetries)
{
    while (m_registryBaseUrl.endsWith(QLatin1Char('/'))) {
        m_registryBaseUrl.chop(1);
    }
}

Domain::PackageItem NpmPackageDownloader::resolveAndDownload(
    const Domain::PackageItem& package,
    const QString& targetDirectory)
{
    const QString packagesDir = QDir(targetDirectory).filePath(QStringLiteral("rawPackages"));
    QDir().mkpath(packagesDir);

    QNetworkAccessManager nam;
    QString chosenVersion = package.resolvedVersion;
    QString tarballUrl = package.tarballUrl;

    if (tarballUrl.isEmpty() || chosenVersion.isEmpty()) {
        const QUrl metadataUrl(QStringLiteral("%1/%2").arg(m_registryBaseUrl, package.name));
        const QByteArray body = httpGetWithRetry(nam, metadataUrl, 45'000);
        const QJsonObject metadata = QJsonDocument::fromJson(body).object();

        const QJsonObject distTags = metadata.value(QStringLiteral("dist-tags")).toObject();
        const QJsonObject versions = metadata.value(QStringLiteral("versions")).toObject();
        const QString latestVersion = distTags.value(QStringLiteral("latest")).toString();

        if (!chosenVersion.isEmpty() && versions.contains(chosenVersion)) {
            // Keep already-resolved version
        } else if (!package.requestedVersion.isEmpty() && versions.contains(package.requestedVersion)) {
            chosenVersion = package.requestedVersion;
        } else if (!latestVersion.isEmpty() && versions.contains(latestVersion)) {
            chosenVersion = latestVersion;
        } else if (!versions.isEmpty()) {
            chosenVersion = versions.keys().constLast();
        } else {
            throw std::runtime_error(
                QStringLiteral("No valid version found for package: %1").arg(package.name).toStdString());
        }

        const QJsonObject versionInfo = versions.value(chosenVersion).toObject();
        tarballUrl = versionInfo.value(QStringLiteral("dist")).toObject()
                         .value(QStringLiteral("tarball")).toString();
        if (tarballUrl.isEmpty()) {
            throw std::runtime_error(
                QStringLiteral("Tarball URL missing for %1@%2").arg(package.name, chosenVersion).toStdString());
        }
    }

    QString safePkgName = package.name;
    safePkgName.remove(QLatin1Char('@')).replace(QLatin1Char('/'), QLatin1Char('-'));

    const QString fileName = QStringLiteral("%1-%2.tgz").arg(safePkgName, chosenVersion);
    const QString localFilePath = QDir(packagesDir).filePath(fileName);

    const QByteArray tarballBytes = httpGetWithRetry(nam, QUrl(tarballUrl), 180'000);
    QFile outFile(localFilePath);
    if (!outFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        throw std::runtime_error(
            QStringLiteral("Failed to write tarball: %1").arg(localFilePath).toStdString());
    }
    if (outFile.write(tarballBytes) != tarballBytes.size() || !outFile.flush()) {
        throw std::runtime_error(
            QStringLiteral("Incomplete write for tarball: %1").arg(localFilePath).toStdString());
    }

    Domain::PackageItem result = package;
    result.resolvedVersion = chosenVersion;
    result.tarballUrl = tarballUrl;
    result.localFilePath = localFilePath;
    result.status = Domain::PackageStatus::Compressing;
    return result;
}

QByteArray NpmPackageDownloader::httpGetWithRetry(
    QNetworkAccessManager& nam,
    const QUrl& url,
    int timeoutMs) const
{
    QString lastError;
    for (int attempt = 0; attempt < m_maxRetries; ++attempt) {
        QNetworkRequest request(url);
        request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                             QNetworkRequest::NoLessSafeRedirectPolicy);
        // Disable HTTP/2 to avoid CDN stream resets ("Operation canceled") on large tarballs
        request.setAttribute(QNetworkRequest::Http2AllowedAttribute, false);

        QNetworkReply* reply = nam.get(request);
        QEventLoop loop;
        QTimer timer;
        timer.setSingleShot(true);
        bool timedOut = false;

        QObject::connect(reply, &QNetworkReply::readyRead, &timer, [&]() {
            if (!timedOut) {
                timer.start(timeoutMs);
            }
        });

        QObject::connect(&timer, &QTimer::timeout, &loop, [&]() {
            timedOut = true;
            lastError = QStringLiteral("Download stalled after %1s: %2")
                            .arg(timeoutMs / 1000)
                            .arg(url.toString());
            reply->abort();
        });

        QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);

        timer.start(timeoutMs);
        loop.exec();
        timer.stop();

        const auto error = reply->error();
        const QString replyErrorString = reply->errorString();
        QByteArray data;
        if (!timedOut && error == QNetworkReply::NoError) {
            data = reply->readAll();
        }

        reply->disconnect();
        delete reply;

        if (!timedOut && error == QNetworkReply::NoError) {
            return data;
        }

        if (!timedOut) {
            lastError = replyErrorString;
        }
    }

    throw std::runtime_error(lastError.toStdString());
}

} // namespace NpmMirror::Infrastructure