#pragma once

#include <QtGlobal>
#include <QString>

namespace NpmMirror::Domain {

struct RemoteServerConfig {
    QString host;
    quint16 port = 22;
    QString username;
    QString password;
    QString remoteDirectory;

    bool operator==(const RemoteServerConfig&) const = default;
};

} // namespace NpmMirror::Domain
