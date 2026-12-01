#include "infrastructure/manifest/JsonManifestProcessor.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QRegularExpression>
#include <stdexcept>

namespace NpmMirror::Infrastructure {

Domain::PackageManifest JsonManifestProcessor::parseManifest(const QString& filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        throw std::runtime_error(
            QStringLiteral("Failed to open manifest: %1").arg(filePath).toStdString());
    }

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        throw std::runtime_error(
            QStringLiteral("Invalid JSON in manifest %1: %2")
                .arg(filePath, parseError.errorString())
                .toStdString());
    }

    const QJsonObject root = doc.object();
    const QString fallbackName = QFileInfo(filePath).dir().dirName();
    const QString projectName = root.value(QStringLiteral("name")).toString(fallbackName);

    return Domain::PackageManifest{
        .sourcePath = filePath,
        .projectName = projectName,
        .dependencies = readDependencyMap(root, QStringLiteral("dependencies")),
        .devDependencies = readDependencyMap(root, QStringLiteral("devDependencies")),
        .updatedContent = root
    };
}

QList<Domain::PackageItem> JsonManifestProcessor::extractUniquePackages(
    const QList<Domain::PackageManifest>& manifests)
{
    static const QRegularExpression prefixRegex(QStringLiteral("^[\\^~>=<]+"));
    QMap<QString, Domain::PackageItem> uniqueMap;

    auto collect = [&](const QMap<QString, QString>& deps) {
        for (auto it = deps.cbegin(); it != deps.cend(); ++it) {
            if (!uniqueMap.contains(it.key())) {
                QString cleanVersion = it.value();
                cleanVersion.remove(prefixRegex);
                cleanVersion = cleanVersion.trimmed();

                uniqueMap.insert(it.key(), Domain::PackageItem{
                    .name = it.key(),
                    .requestedVersion = cleanVersion
                });
            }
        }
    };

    for (const auto& manifest : manifests) {
        collect(manifest.dependencies);
        collect(manifest.devDependencies);
    }

    return uniqueMap.values();
}

QString JsonManifestProcessor::generateUpdatedManifest(
    const Domain::PackageManifest& manifest,
    const QMap<QString, QString>& resolvedVersions,
    const QString& outputDirectory)
{
    QJsonObject updatedData = manifest.updatedContent.value_or(QJsonObject{});
    updateDependencySection(updatedData, QStringLiteral("dependencies"), resolvedVersions);
    updateDependencySection(updatedData, QStringLiteral("devDependencies"), resolvedVersions);

    const QString manifestsDirPath = QDir(outputDirectory).filePath(QStringLiteral("updatedManifests"));
    QDir().mkpath(manifestsDirPath);

    static const QRegularExpression nonSafeChars(QStringLiteral("[^a-zA-Z0-9\\-]"));
    QString safeProjectName = manifest.projectName;
    safeProjectName.remove(nonSafeChars);
    if (safeProjectName.isEmpty()) {
        safeProjectName = QStringLiteral("project");
    }

    const QString outputFilePath =
        QDir(manifestsDirPath).filePath(QStringLiteral("%1-package.json").arg(safeProjectName));

    QFile outFile(outputFilePath);
    if (!outFile.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        throw std::runtime_error(
            QStringLiteral("Failed to write updated manifest: %1").arg(outputFilePath).toStdString());
    }

    outFile.write(QJsonDocument(updatedData).toJson(QJsonDocument::Indented));
    return outputFilePath;
}

QMap<QString, QString> JsonManifestProcessor::readDependencyMap(
    const QJsonObject& root,
    const QString& key)
{
    QMap<QString, QString> result;
    const QJsonObject depsObj = root.value(key).toObject();
    for (auto it = depsObj.begin(); it != depsObj.end(); ++it) {
        result.insert(it.key(), it.value().toString());
    }
    return result;
}

void JsonManifestProcessor::updateDependencySection(
    QJsonObject& root,
    const QString& key,
    const QMap<QString, QString>& resolvedVersions)
{
    if (!root.contains(key) || !root.value(key).isObject()) {
        return;
    }

    QJsonObject section = root.value(key).toObject();
    for (auto it = section.begin(); it != section.end(); ++it) {
        if (resolvedVersions.contains(it.key())) {
            section.insert(it.key(), QStringLiteral("^%1").arg(resolvedVersions.value(it.key())));
        }
    }
    root.insert(key, section);
}

} // namespace NpmMirror::Infrastructure
