#include "presentation/viewmodels/DashboardViewModel.h"

#include <QClipboard>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QGuiApplication>
#include <QMetaObject>
#include <QUrl>
#include <QtConcurrent>

namespace NpmMirror::Presentation {

DashboardViewModel::DashboardViewModel(
    Application::MirrorWorkflowCoordinator& coordinator,
    Domain::IPackageRepository& repository,
    Domain::IRemoteUploader& uploader,
    Application::RepositoryResetService& resetService,
    PackageListModel& packageListModel,
    QObject* parent)
    : QObject(parent)
    , m_coordinator(coordinator)
    , m_repository(repository)
    , m_uploader(uploader)
    , m_resetService(resetService)
    , m_packageListModel(packageListModel)
    , m_outputDirectory(QDir::current().filePath(QStringLiteral("repositories")))
{
    QDir().mkpath(m_outputDirectory);

    m_flushTimer.setInterval(100);
    m_flushTimer.setSingleShot(true);
    connect(&m_flushTimer, &QTimer::timeout, this, &DashboardViewModel::flushPendingUi);

    m_cachedPackagesCount = m_repository.getPackageCount();
    if (auto cfg = m_repository.getLastServerConfig()) {
        m_host = cfg->host;
        m_port = static_cast<int>(cfg->port);
        m_username = cfg->username;
        m_password = cfg->password;
        m_remoteDirectory = cfg->remoteDirectory;
    }
}

QString DashboardViewModel::selectedFilesSummary() const
{
    if (m_selectedManifestPaths.isEmpty()) {
        return tr("No package.json files selected");
    }
    return tr("%1 package.json file(s) loaded").arg(m_selectedManifestPaths.size());
}

void DashboardViewModel::setSelectedManifestUrls(const QList<QUrl>& urls)
{
    int added = 0;
    for (const QUrl& url : urls) {
        const QString localPath = url.toLocalFile();
        if (!localPath.isEmpty() && !m_selectedManifestPaths.contains(localPath)) {
            m_selectedManifestPaths.append(localPath);
            ++added;
        }
    }
    if (added > 0) {
        appendLogLine(tr("Added %1 package.json file(s) (total: %2).")
                          .arg(added)
                          .arg(m_selectedManifestPaths.size()));
        emit stateChanged();
    }
}

void DashboardViewModel::clearSelectedManifests()
{
    if (!m_selectedManifestPaths.isEmpty()) {
        m_selectedManifestPaths.clear();
        appendLogLine(tr("Cleared selected package.json files."));
        emit stateChanged();
    }
}

void DashboardViewModel::setOutputDirectoryUrl(const QUrl& url)
{
    if (url.isValid()) {
        setOutputDirectory(url.toLocalFile());
    }
}

void DashboardViewModel::setOutputDirectory(const QString& path)
{
    if (!path.isEmpty() && m_outputDirectory != path) {
        m_outputDirectory = path;
        QDir().mkpath(m_outputDirectory);
        appendLogLine(tr("Configured output directory: %1").arg(m_outputDirectory));
        emit stateChanged();
    }
}

void DashboardViewModel::openOutputDirectory() const
{
    if (!m_outputDirectory.isEmpty() && QDir(m_outputDirectory).exists()) {
        QDesktopServices::openUrl(QUrl::fromLocalFile(m_outputDirectory));
    }
}

void DashboardViewModel::startSync()
{
    if (m_isSyncing || m_selectedManifestPaths.isEmpty()) {
        return;
    }

    m_isSyncing = true;
    emit stateChanged();

    const QStringList manifests = m_selectedManifestPaths;
    const QString outDir = m_outputDirectory;

    (void)QtConcurrent::run([this, manifests, outDir]() {
        try {
            const QStringList generated = m_coordinator.processAndSyncPackages(
                manifests, outDir,
                [this](const QString& msg, double pct) { enqueueProgress(msg, pct); });

            QMetaObject::invokeMethod(this, [this, generated]() {
                m_isSyncing = false;
                refreshCacheList();
                appendLogLine(tr("Generated %1 updated manifest(s).").arg(generated.size()));
                emit stateChanged();
            }, Qt::QueuedConnection);
        } catch (const std::exception& ex) {
            const QString err = QString::fromUtf8(ex.what());
            QMetaObject::invokeMethod(this, [this, err]() {
                m_isSyncing = false;
                refreshCacheList();
                appendLogLine(tr("Sync failed: %1").arg(err));
                emit stateChanged();
            }, Qt::QueuedConnection);
        }
    });
}

void DashboardViewModel::testConnection()
{
    const auto cfg = currentServerConfig();
    m_deployStatusMessage = tr("Testing SSH/SFTP connection to %1:%2...").arg(cfg.host).arg(cfg.port);
    m_deployStatusOk = true;
    emit deployStatusChanged();
    appendLogLine(m_deployStatusMessage);

    (void)QtConcurrent::run([this, cfg]() {
        try {
            const bool ok = m_uploader.testConnection(cfg);
            QMetaObject::invokeMethod(this, [this, ok, cfg]() {
                m_deployStatusOk = ok;
                m_deployStatusMessage = ok
                    ? tr("Connected to %1:%2 successfully.").arg(cfg.host).arg(cfg.port)
                    : tr("Connection failed.");
                emit deployStatusChanged();
                appendLogLine(m_deployStatusMessage);
            }, Qt::QueuedConnection);
        } catch (const std::exception& ex) {
            const QString err = QString::fromUtf8(ex.what());
            QMetaObject::invokeMethod(this, [this, err]() {
                m_deployStatusOk = false;
                m_deployStatusMessage = tr("Connection error: %1").arg(err);
                emit deployStatusChanged();
                appendLogLine(m_deployStatusMessage);
            }, Qt::QueuedConnection);
        }
    });
}

void DashboardViewModel::startDeploy()
{
    if (m_isSyncing) {
        return;
    }

    m_isSyncing = true;
    m_deployStatusOk = true;
    m_deployStatusMessage = tr("Deploying compressed packages to %1...").arg(m_host.trimmed());
    emit stateChanged();
    emit deployStatusChanged();

    const QString outDir = m_outputDirectory;
    const auto cfg = currentServerConfig();

    (void)QtConcurrent::run([this, outDir, cfg]() {
        try {
            const QStringList uploaded = m_coordinator.deployToRemoteServer(
                outDir, cfg,
                [this](const QString& msg, double pct) { enqueueProgress(msg, pct); });

            QMetaObject::invokeMethod(this, [this, uploaded]() {
                m_isSyncing = false;
                m_deployStatusOk = true;
                m_deployStatusMessage = tr("Deploy complete: %1 file(s) uploaded.").arg(uploaded.size());
                appendLogLine(m_deployStatusMessage);
                emit stateChanged();
                emit deployStatusChanged();
            }, Qt::QueuedConnection);
        } catch (const std::exception& ex) {
            const QString err = QString::fromUtf8(ex.what());
            QMetaObject::invokeMethod(this, [this, err]() {
                m_isSyncing = false;
                m_deployStatusOk = false;
                m_deployStatusMessage = tr("Deploy failed: %1").arg(err);
                appendLogLine(m_deployStatusMessage);
                emit stateChanged();
                emit deployStatusChanged();
            }, Qt::QueuedConnection);
        }
    });
}

void DashboardViewModel::redeployPackage(const QString& name, const QString& version)
{
    if (m_isSyncing || name.isEmpty()) {
        return;
    }

    m_isSyncing = true;
    m_deployStatusOk = true;
    m_deployStatusMessage = tr("Re-deploying %1@%2...").arg(name, version);
    m_redeployingPackageKey = QStringLiteral("%1@%2").arg(name, version);
    appendLogLine(m_deployStatusMessage);
    emit stateChanged();
    emit deployStatusChanged();

    const QString outDir = m_outputDirectory;
    const auto cfg = currentServerConfig();

    (void)QtConcurrent::run([this, name, version, outDir, cfg]() {
        if (!cfg.host.isEmpty()) {
            m_repository.saveServerConfig(cfg);
        }

        const Domain::PackageItem result = m_coordinator.redeploySinglePackage(name, version, outDir);

        QMetaObject::invokeMethod(this, [this, result]() {
            m_isSyncing = false;
            m_redeployingPackageKey.clear();
            m_packageListModel.updatePackage(result);
            m_cachedPackagesCount = m_repository.getPackageCount();

            if (result.status == Domain::PackageStatus::Completed) {
                m_deployStatusOk = true;
                m_deployStatusMessage = tr("Re-deployed %1@%2 successfully.")
                    .arg(result.name, result.resolvedVersion);
            } else {
                m_deployStatusOk = false;
                m_deployStatusMessage = tr("Re-deploy failed for %1@%2: %3")
                    .arg(result.name, result.resolvedVersion, result.errorLog);
            }

            appendLogLine(m_deployStatusMessage);
            emit stateChanged();
            emit deployStatusChanged();
        }, Qt::QueuedConnection);
    });
}

void DashboardViewModel::refreshCacheList()
{
    m_packageListModel.setPackages(m_repository.getAllPackages());
    m_cachedPackagesCount = m_repository.getPackageCount();
    emit stateChanged();
}

void DashboardViewModel::requestReset()
{
    m_isResetConfirming = true;
    emit stateChanged();
}

void DashboardViewModel::cancelReset()
{
    m_isResetConfirming = false;
    emit stateChanged();
}

void DashboardViewModel::confirmReset()
{
    m_isResetConfirming = false;
    const auto result = m_resetService.resetAll(m_outputDirectory);
    refreshCacheList();
    appendLogLine(tr("Reset complete: %1 file(s) removed.").arg(result.deletedFiles));
    emit stateChanged();
}

void DashboardViewModel::copyLogsToClipboard() const
{
    if (QClipboard* cb = QGuiApplication::clipboard()) {
        cb->setText(logText());
    }
}

void DashboardViewModel::enqueueProgress(const QString& message, double percent)
{
    {
        std::scoped_lock lock(m_uiMutex);
        m_pendingMsg = message;
        m_pendingPct = percent;
        m_pendingLogs.append(message);
    }
    QMetaObject::invokeMethod(&m_flushTimer, [this]() {
        if (!m_flushTimer.isActive()) {
            m_flushTimer.start();
        }
    }, Qt::QueuedConnection);
}

void DashboardViewModel::appendLogLine(const QString& line)
{
    m_logLines.append(line);
    if (m_logLines.size() > 500) {
        m_logLines.removeFirst();
    }
    emit logChanged();
}

void DashboardViewModel::flushPendingUi()
{
    QString msg;
    double pct = 0.0;
    QStringList logs;

    {
        std::scoped_lock lock(m_uiMutex);
        msg = m_pendingMsg;
        pct = m_pendingPct;
        logs.swap(m_pendingLogs);
    }

    m_progressMessage = msg;
    m_progressPercent = pct;
    emit progressChanged();

    if (!logs.isEmpty()) {
        m_logLines.append(logs);
        while (m_logLines.size() > 500) {
            m_logLines.removeFirst();
        }
        emit logChanged();
    }
}

void DashboardViewModel::browseManifestFiles()
{
    const QStringList files = QFileDialog::getOpenFileNames(
        nullptr,
        tr("Select package.json Files"),
        QDir::homePath(),
        tr("JSON Files (*.json)"),
        nullptr,
        QFileDialog::DontUseNativeDialog);

    if (files.isEmpty()) {
        return;
    }

    int added = 0;
    for (const QString& localPath : files) {
        if (!m_selectedManifestPaths.contains(localPath)) {
            m_selectedManifestPaths.append(localPath);
            ++added;
        }
    }
    if (added > 0) {
        appendLogLine(tr("Added %1 package.json file(s) (total: %2).")
                          .arg(added)
                          .arg(m_selectedManifestPaths.size()));
        emit stateChanged();
    }
}

void DashboardViewModel::browseOutputDirectory()
{
    const QString dir = QFileDialog::getExistingDirectory(
        nullptr,
        tr("Select Mirror Output Directory"),
        m_outputDirectory.isEmpty() ? QDir::homePath() : m_outputDirectory,
        QFileDialog::ShowDirsOnly | QFileDialog::DontUseNativeDialog);

    if (!dir.isEmpty()) {
        setOutputDirectory(dir);
    }
}

Domain::RemoteServerConfig DashboardViewModel::currentServerConfig() const
{
    return Domain::RemoteServerConfig{
        .host = m_host.trimmed(),
        .port = static_cast<quint16>(m_port > 0 && m_port <= 65535 ? m_port : 22),
        .username = m_username.trimmed(),
        .password = m_password,
        .remoteDirectory = m_remoteDirectory.trimmed()
    };
}

} // namespace NpmMirror::Presentation