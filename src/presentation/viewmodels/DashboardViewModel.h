#pragma once

#include "application/MirrorWorkflowCoordinator.h"
#include "application/RepositoryResetService.h"
#include "domain/interfaces/IPackageRepository.h"
#include "domain/interfaces/IRemoteUploader.h"
#include "presentation/models/PackageListModel.h"
#include <QObject>
#include <QStringList>
#include <QTimer>
#include <mutex>

namespace NpmMirror::Presentation {

class DashboardViewModel final : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool isSyncing READ isSyncing NOTIFY stateChanged)
    Q_PROPERTY(QString redeployingPackageKey READ redeployingPackageKey NOTIFY stateChanged)
    Q_PROPERTY(bool isResetConfirming READ isResetConfirming NOTIFY stateChanged)
    Q_PROPERTY(int cachedPackagesCount READ cachedPackagesCount NOTIFY stateChanged)
    Q_PROPERTY(QString outputDirectory READ outputDirectory WRITE setOutputDirectory NOTIFY stateChanged)
    Q_PROPERTY(QString selectedFilesSummary READ selectedFilesSummary NOTIFY stateChanged)
    Q_PROPERTY(double progressPercent READ progressPercent NOTIFY progressChanged)
    Q_PROPERTY(QString progressMessage READ progressMessage NOTIFY progressChanged)
    Q_PROPERTY(QString logText READ logText NOTIFY logChanged)

    Q_PROPERTY(QString host MEMBER m_host NOTIFY serverConfigChanged)
    Q_PROPERTY(int port MEMBER m_port NOTIFY serverConfigChanged)
    Q_PROPERTY(QString username MEMBER m_username NOTIFY serverConfigChanged)
    Q_PROPERTY(QString password MEMBER m_password NOTIFY serverConfigChanged)
    Q_PROPERTY(QString remoteDirectory MEMBER m_remoteDirectory NOTIFY serverConfigChanged)
    Q_PROPERTY(QString deployStatusMessage READ deployStatusMessage NOTIFY deployStatusChanged)
    Q_PROPERTY(bool deployStatusOk READ deployStatusOk NOTIFY deployStatusChanged)

public:
    DashboardViewModel(
        Application::MirrorWorkflowCoordinator& coordinator,
        Domain::IPackageRepository& repository,
        Domain::IRemoteUploader& uploader,
        Application::RepositoryResetService& resetService,
        PackageListModel& packageListModel,
        QObject* parent = nullptr);

    bool isSyncing() const { return m_isSyncing; }
    QString redeployingPackageKey() const { return m_redeployingPackageKey; }
    bool isResetConfirming() const { return m_isResetConfirming; }
    int cachedPackagesCount() const { return m_cachedPackagesCount; }
    QString outputDirectory() const { return m_outputDirectory; }
    QString selectedFilesSummary() const;
    double progressPercent() const { return m_progressPercent; }
    QString progressMessage() const { return m_progressMessage; }
    QString logText() const { return m_logLines.join(QLatin1Char('\n')); }
    QString deployStatusMessage() const { return m_deployStatusMessage; }
    bool deployStatusOk() const { return m_deployStatusOk; }

    Q_INVOKABLE void setSelectedManifestUrls(const QList<QUrl>& urls);
    Q_INVOKABLE void clearSelectedManifests();
    Q_INVOKABLE void browseManifestFiles();
    Q_INVOKABLE void browseOutputDirectory();
    Q_INVOKABLE void setOutputDirectoryUrl(const QUrl& url);
    void setOutputDirectory(const QString& path);
    Q_INVOKABLE void openOutputDirectory() const;

    Q_INVOKABLE void startSync();
    Q_INVOKABLE void testConnection();
    Q_INVOKABLE void startDeploy();
    Q_INVOKABLE void redeployPackage(const QString& name, const QString& version);
    Q_INVOKABLE void refreshCacheList();
    Q_INVOKABLE void requestReset();
    Q_INVOKABLE void cancelReset();
    Q_INVOKABLE void confirmReset();
    Q_INVOKABLE void copyLogsToClipboard() const;

signals:
    void stateChanged();
    void progressChanged();
    void logChanged();
    void serverConfigChanged();
    void deployStatusChanged();

private:
    void enqueueProgress(const QString& message, double percent);
    void appendLogLine(const QString& line);
    void flushPendingUi();
    Domain::RemoteServerConfig currentServerConfig() const;

    Application::MirrorWorkflowCoordinator& m_coordinator;
    Domain::IPackageRepository& m_repository;
    Domain::IRemoteUploader& m_uploader;
    Application::RepositoryResetService& m_resetService;
    PackageListModel& m_packageListModel;

    bool m_isSyncing = false;
    bool m_isResetConfirming = false;
    int m_cachedPackagesCount = 0;
    QString m_redeployingPackageKey;
    QString m_outputDirectory;
    QStringList m_selectedManifestPaths;

    double m_progressPercent = 0.0;
    QString m_progressMessage;
    QStringList m_logLines;

    QString m_host;
    int m_port = 22;
    QString m_username;
    QString m_password;
    QString m_remoteDirectory;
    QString m_deployStatusMessage;
    bool m_deployStatusOk = true;

    std::mutex m_uiMutex;
    QString m_pendingMsg;
    double m_pendingPct = 0.0;
    QStringList m_pendingLogs;
    QTimer m_flushTimer;
};

} // namespace NpmMirror::Presentation