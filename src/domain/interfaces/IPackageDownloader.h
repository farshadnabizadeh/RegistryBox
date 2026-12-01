#pragma once

#include "domain/models/PackageItem.h"
#include <QString>

namespace NpmMirror::Domain {

class IPackageDownloader {
public:
    virtual ~IPackageDownloader() = default;

    virtual PackageItem resolveAndDownload(
        const PackageItem& package,
        const QString& targetDirectory) = 0;
};

} // namespace NpmMirror::Domain
