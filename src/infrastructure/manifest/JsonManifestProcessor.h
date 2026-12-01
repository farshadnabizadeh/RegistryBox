#pragma once

#include "domain/interfaces/IManifestProcessor.h"
#include <QJsonObject>

namespace NpmMirror::Infrastructure {

class JsonManifestProcessor final : public Domain::IManifestProcessor {
public:
    Domain::PackageManifest parseManifest(const QString& filePath) override;

    QList<Domain::PackageItem> extractUniquePackages(
        const QList<Domain::PackageManifest>& manifests) override;

    QString generateUpdatedManifest(
        const Domain::PackageManifest& manifest,
        const QMap<QString, QString>& resolvedVersions,
        const QString& outputDirectory) override;

private:
    static QMap<QString, QString> readDependencyMap(
        const QJsonObject& root,
        const QString& key);

    static void updateDependencySection(
        QJsonObject& root,
        const QString& key,
        const QMap<QString, QString>& resolvedVersions);
};

} // namespace NpmMirror::Infrastructure
