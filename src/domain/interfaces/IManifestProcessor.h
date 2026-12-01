#pragma once

#include "domain/models/PackageItem.h"
#include "domain/models/PackageManifest.h"
#include <QList>
#include <QMap>
#include <QString>

namespace NpmMirror::Domain {

class IManifestProcessor {
public:
    virtual ~IManifestProcessor() = default;

    virtual PackageManifest parseManifest(const QString& filePath) = 0;

    virtual QList<PackageItem> extractUniquePackages(
        const QList<PackageManifest>& manifests) = 0;

    virtual QString generateUpdatedManifest(
        const PackageManifest& manifest,
        const QMap<QString, QString>& resolvedVersions,
        const QString& outputDirectory) = 0;
};

} // namespace NpmMirror::Domain
