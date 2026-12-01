#pragma once

#include "domain/interfaces/IDependencyTreeResolver.h"
#include <QJsonObject>
#include <QMap>
#include <QString>

namespace NpmMirror::Infrastructure {

class NpmLockfileTreeResolver final : public Domain::IDependencyTreeResolver {
public:
    explicit NpmLockfileTreeResolver(const QString& npmCommand = {});

    QList<Domain::PackageItem> resolveTransitiveDependencies(
        const QList<Domain::PackageManifest>& manifests,
        const QString& tempWorkspace) override;

private:
    QString m_npmCommand;

    static QList<Domain::PackageItem> extractPackagesFromLockfile(const QJsonObject& lockData);
    static void walkV1Dependencies(
        const QJsonObject& dependenciesObj,
        QList<Domain::PackageItem>& outPackages);
    static QJsonObject toJsonObject(const QMap<QString, QString>& map);
};

} // namespace NpmMirror::Infrastructure
