#pragma once

#include "domain/interfaces/IPackageDownloader.h"
#include <QByteArray>
#include <QString>
#include <QUrl>

class QNetworkAccessManager;

namespace NpmMirror::Infrastructure {

class NpmPackageDownloader final : public Domain::IPackageDownloader {
public:
    explicit NpmPackageDownloader(
        QString registryBaseUrl = QStringLiteral("https://registry.npmjs.org"),
        int maxRetries = 3);

    Domain::PackageItem resolveAndDownload(
        const Domain::PackageItem& package,
        const QString& targetDirectory) override;

private:
    QString m_registryBaseUrl;
    int m_maxRetries;

    QByteArray httpGetWithRetry(
        QNetworkAccessManager& nam,
        const QUrl& url,
        int timeoutMs) const;
};

} // namespace NpmMirror::Infrastructure
