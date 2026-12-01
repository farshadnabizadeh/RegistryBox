#pragma once

#include "domain/interfaces/ICompressionService.h"

namespace NpmMirror::Infrastructure {

class BrotliCompressionService final : public Domain::ICompressionService {
public:
    explicit BrotliCompressionService(int quality = 6);

    QString compressFile(
        const QString& sourceFilePath,
        const QString& outputDirectory) override;

private:
    int m_quality;
};

} // namespace NpmMirror::Infrastructure
