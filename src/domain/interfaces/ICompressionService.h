#pragma once

#include <QString>

namespace NpmMirror::Domain {

class ICompressionService {
public:
    virtual ~ICompressionService() = default;

    virtual QString compressFile(
        const QString& sourceFilePath,
        const QString& outputDirectory) = 0;
};

} // namespace NpmMirror::Domain
