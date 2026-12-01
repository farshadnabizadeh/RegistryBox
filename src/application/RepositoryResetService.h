#pragma once

#include "domain/interfaces/IPackageRepository.h"
#include <QString>

namespace NpmMirror::Application {

struct ResetResult {
    int deletedFiles = 0;
    QString targetPath;
};

class RepositoryResetService {
public:
    explicit RepositoryResetService(
        Domain::IPackageRepository& repository,
        QString defaultRepoPath = {});

    ResetResult resetAll(const QString& customPath = {});

private:
    Domain::IPackageRepository& m_repository;
    QString m_defaultRepoPath;
};

} // namespace NpmMirror::Application
