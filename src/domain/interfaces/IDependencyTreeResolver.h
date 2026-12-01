#pragma once

#include "domain/models/PackageItem.h"
#include "domain/models/PackageManifest.h"
#include <QList>
#include <QString>

namespace NpmMirror::Domain {

class IDependencyTreeResolver {
public:
    virtual ~IDependencyTreeResolver() = default;

    virtual QList<PackageItem> resolveTransitiveDependencies(
        const QList<PackageManifest>& manifests,
        const QString& tempWorkspace) = 0;
};

} // namespace NpmMirror::Domain
