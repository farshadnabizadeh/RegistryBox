#include "infrastructure/npm/NpmLockfileTreeResolver.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>

namespace NpmMirror::Infrastructure {

NpmLockfileTreeResolver::NpmLockfileTreeResolver(const QString& npmCommand)
{
    if (!npmCommand.isEmpty()) {
        m_npmCommand = npmCommand;
    } else {
        const QString found = QStandardPaths::findExecutable(QStringLiteral("npm"));
        m_npmCommand = found.isEmpty() ? QStringLiteral("npm") : found;
    }
}

QList<Domain::PackageItem> NpmLockfileTreeResolver::resolveTransitiveDependencies(
    const QList<Domain::PackageManifest>& manifests,
    const QString& tempWorkspace)
{
    const QString resolutionDir = QDir(tempWorkspace).filePath(QStringLiteral("transitiveResolution"));
    QDir().mkpath(resolutionDir);

    static const QRegularExpression nonSafeChars(QStringLiteral("[^a-zA-Z0-9\\-]"));
    QMap<QString, Domain::PackageItem> dedupMap;

    for (int i = 0; i < manifests.size(); ++i) {
        const auto& manifest = manifests.at(i);
        const int index = i + 1;

        QString safeName = manifest.projectName;
        safeName.remove(nonSafeChars);
        if (safeName.isEmpty()) {
            safeName = QStringLiteral("project%1").arg(index);
        }

        const QString isolatedDir =
            QDir(resolutionDir).filePath(QStringLiteral("%1-%2").arg(safeName).arg(index));
        QDir().mkpath(isolatedDir);

        const QJsonObject manifestObj{
            {QStringLiteral("name"), QStringLiteral("resolver-%1").arg(safeName.toLower())},
            {QStringLiteral("version"), QStringLiteral("1.0.0")},
            {QStringLiteral("private"), true},
            {QStringLiteral("dependencies"), toJsonObject(manifest.dependencies)},
            {QStringLiteral("devDependencies"), toJsonObject(manifest.devDependencies)}
        };

        QFile tempManifest(QDir(isolatedDir).filePath(QStringLiteral("package.json")));
        if (tempManifest.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
            tempManifest.write(QJsonDocument(manifestObj).toJson(QJsonDocument::Indented));
            tempManifest.close();
        }

        QProcess npmProcess;
        npmProcess.setWorkingDirectory(isolatedDir);
        npmProcess.start(m_npmCommand, {
            QStringLiteral("install"),
            QStringLiteral("--package-lock-only"),
            QStringLiteral("--legacy-peer-deps"),
            QStringLiteral("--no-audit"),
            QStringLiteral("--no-fund"),
            QStringLiteral("--ignore-scripts")
        });
        npmProcess.waitForFinished(-1);

        QFile lockFile(QDir(isolatedDir).filePath(QStringLiteral("package-lock.json")));
        if (lockFile.exists() && lockFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
            const QJsonDocument lockDoc = QJsonDocument::fromJson(lockFile.readAll());
            if (lockDoc.isObject()) {
                const auto items = extractPackagesFromLockfile(lockDoc.object());
                for (const auto& item : items) {
                    const QString key = QStringLiteral("%1@%2").arg(item.name, item.resolvedVersion);
                    if (!dedupMap.contains(key)) {
                        dedupMap.insert(key, item);
                    }
                }
            }
        }
    }

    // Fallback to direct dependencies if lockfile resolution produced nothing
    if (dedupMap.isEmpty()) {
        static const QRegularExpression prefixRegex(QStringLiteral("^[\\^~>=<]+"));
        auto collectDirect = [&](const QMap<QString, QString>& deps) {
            for (auto it = deps.cbegin(); it != deps.cend(); ++it) {
                QString cleanVersion = it.value();
                cleanVersion.remove(prefixRegex);
                cleanVersion = cleanVersion.trimmed();
                const QString key = QStringLiteral("%1@%2").arg(it.key(), cleanVersion);
                if (!dedupMap.contains(key)) {
                    dedupMap.insert(key, Domain::PackageItem{
                        .name = it.key(),
                        .requestedVersion = cleanVersion
                    });
                }
            }
        };

        for (const auto& manifest : manifests) {
            collectDirect(manifest.dependencies);
            collectDirect(manifest.devDependencies);
        }
    }

    return dedupMap.values();
}

QList<Domain::PackageItem> NpmLockfileTreeResolver::extractPackagesFromLockfile(
    const QJsonObject& lockData)
{
    QList<Domain::PackageItem> packageList;
    const QJsonObject packagesObj = lockData.value(QStringLiteral("packages")).toObject();

    for (auto it = packagesObj.constBegin(); it != packagesObj.constEnd(); ++it) {
        if (it.key().isEmpty()) {
            continue;
        }

        const QJsonObject pkgInfo = it.value().toObject();
        const QStringList parts = it.key().split(QStringLiteral("node_modules/"));
        const QString rawName = parts.isEmpty() ? QString{} : parts.constLast();
        const QString pkgName = pkgInfo.value(QStringLiteral("name")).toString(rawName);
        const QString version = pkgInfo.value(QStringLiteral("version")).toString();
        const QString resolved = pkgInfo.value(QStringLiteral("resolved")).toString();

        if (pkgName.isEmpty() || version.isEmpty()) {
            continue;
        }

        packageList.append(Domain::PackageItem{
            .name = pkgName,
            .requestedVersion = version,
            .resolvedVersion = version,
            .tarballUrl = resolved
        });
    }

    if (packageList.isEmpty()) {
        const QJsonObject depsObj = lockData.value(QStringLiteral("dependencies")).toObject();
        if (!depsObj.isEmpty()) {
            walkV1Dependencies(depsObj, packageList);
        }
    }

    return packageList;
}

void NpmLockfileTreeResolver::walkV1Dependencies(
    const QJsonObject& dependenciesObj,
    QList<Domain::PackageItem>& outPackages)
{
    for (auto it = dependenciesObj.constBegin(); it != dependenciesObj.constEnd(); ++it) {
        const QJsonObject pkgInfo = it.value().toObject();
        const QString version = pkgInfo.value(QStringLiteral("version")).toString();
        const QString resolved = pkgInfo.value(QStringLiteral("resolved")).toString();

        if (!it.key().isEmpty() && !version.isEmpty()) {
            outPackages.append(Domain::PackageItem{
                .name = it.key(),
                .requestedVersion = version,
                .resolvedVersion = version,
                .tarballUrl = resolved
            });
        }

        const QJsonObject nested = pkgInfo.value(QStringLiteral("dependencies")).toObject();
        if (!nested.isEmpty()) {
            walkV1Dependencies(nested, outPackages);
        }
    }
}

QJsonObject NpmLockfileTreeResolver::toJsonObject(const QMap<QString, QString>& map)
{
    QJsonObject obj;
    for (auto it = map.cbegin(); it != map.cend(); ++it) {
        obj.insert(it.key(), it.value());
    }
    return obj;
}

} // namespace NpmMirror::Infrastructure
