#pragma once

#include <QJsonObject>
#include <QMap>
#include <QString>
#include <optional>

namespace NpmMirror::Domain {

struct PackageManifest {
    QString sourcePath;
    QString projectName;
    QMap<QString, QString> dependencies;
    QMap<QString, QString> devDependencies;
    std::optional<QJsonObject> updatedContent;

    bool operator==(const PackageManifest&) const = default;
};

} // namespace NpmMirror::Domain
