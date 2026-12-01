#include "infrastructure/compression/BrotliCompressionService.h"

#include <brotli/encode.h>
#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <algorithm>
#include <cstdint>
#include <stdexcept>

namespace NpmMirror::Infrastructure {

BrotliCompressionService::BrotliCompressionService(int quality)
    : m_quality(std::clamp(quality, BROTLI_MIN_QUALITY, BROTLI_MAX_QUALITY))
{
}

QString BrotliCompressionService::compressFile(
    const QString& sourceFilePath,
    const QString& outputDirectory)
{
    const QString compressedDir =
        QDir(outputDirectory).filePath(QStringLiteral("compressedPackages"));
    QDir().mkpath(compressedDir);

    const QString baseFileName = QFileInfo(sourceFilePath).fileName();
    const QString compressedFilePath =
        QDir(compressedDir).filePath(QStringLiteral("%1.br").arg(baseFileName));

    QFile srcFile(sourceFilePath);
    if (!srcFile.open(QIODevice::ReadOnly)) {
        throw std::runtime_error(
            QStringLiteral("Failed to open source file for compression: %1")
                .arg(sourceFilePath).toStdString());
    }
    const QByteArray rawData = srcFile.readAll();
    srcFile.close();

    size_t encodedSize = BrotliEncoderMaxCompressedSize(static_cast<size_t>(rawData.size()));
    if (encodedSize == 0 && !rawData.isEmpty()) {
        throw std::runtime_error("Input too large for Brotli compression");
    }

    QByteArray compressedData(static_cast<qsizetype>(encodedSize), Qt::Uninitialized);

    const BROTLI_BOOL ok = BrotliEncoderCompress(
        m_quality,
        BROTLI_DEFAULT_WINDOW,
        BROTLI_MODE_GENERIC,
        static_cast<size_t>(rawData.size()),
        reinterpret_cast<const uint8_t*>(rawData.constData()),
        &encodedSize,
        reinterpret_cast<uint8_t*>(compressedData.data()));

    if (ok != BROTLI_TRUE) {
        throw std::runtime_error(
            QStringLiteral("Brotli compression failed for: %1")
                .arg(sourceFilePath).toStdString());
    }

    compressedData.resize(static_cast<qsizetype>(encodedSize));

    QFile dstFile(compressedFilePath);
    if (!dstFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        throw std::runtime_error(
            QStringLiteral("Failed to write compressed file: %1")
                .arg(compressedFilePath).toStdString());
    }
    dstFile.write(compressedData);
    dstFile.close();

    if (QFile::exists(sourceFilePath)) {
        QFile::remove(sourceFilePath);
    }

    return compressedFilePath;
}

} // namespace NpmMirror::Infrastructure
