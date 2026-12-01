#include "application/RepositoryResetService.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <array>

namespace NpmMirror::Application {

RepositoryResetService::RepositoryResetService(
    Domain::IPackageRepository& repository,
    QString defaultRepoPath)
    : m_repository(repository)
    , m_defaultRepoPath(defaultRepoPath.isEmpty()
          ? QDir::current().filePath(QStringLiteral("repositories"))
          : std::move(defaultRepoPath))
{
}

ResetResult RepositoryResetService::resetAll(const QString& customPath)
{
    const QString targetPath = customPath.isEmpty() ? m_defaultRepoPath : customPath;
    int deletedFilesCount = 0;

    m_repository.clearAllTables();

    QDir targetDir(targetPath);
    if (targetDir.exists()) {
        QDirIterator it(targetPath, QDir::Files | QDir::Hidden, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            if (QFile::remove(it.next())) {
                ++deletedFilesCount;
            }
        }
        targetDir.removeRecursively();
    }

    static constexpr std::array subDirs{
        "rawPackages",
        "compressedPackages",
        "updatedManifests",
        "transitiveResolution"
    };
    for (const char* sub : subDirs) {
        QDir(targetPath).mkpath(QString::fromLatin1(sub));
    }

    return ResetResult{
        .deletedFiles = deletedFilesCount,
        .targetPath = targetPath
    };
}

} // namespace NpmMirror::Application
