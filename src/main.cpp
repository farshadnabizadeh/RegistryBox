#include "application/MirrorWorkflowCoordinator.h"
#include "application/RepositoryResetService.h"
#include "infrastructure/compression/BrotliCompressionService.h"
#include "infrastructure/manifest/JsonManifestProcessor.h"
#include "infrastructure/network/SftpRemoteUploader.h"
#include "infrastructure/npm/NpmLockfileTreeResolver.h"
#include "infrastructure/npm/NpmPackageDownloader.h"
#include "infrastructure/persistence/SqlitePackageRepository.h"
#include "presentation/ThemeManager.h"
#include "presentation/models/PackageListModel.h"
#include "presentation/viewmodels/DashboardViewModel.h"

#include <QDir>
#include <QFont>
#include <QFontDatabase>
#include <QApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSGRendererInterface>
#include <QUrl>

int main(int argc, char* argv[])
{
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);

    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("NPM Offline Mirror & Brotli Deployer"));
    app.setWindowIcon(QIcon(QStringLiteral(":/NpmMirror/assets/icon.webp")));

    QQuickStyle::setStyle(QStringLiteral("Basic"));
    QQuickWindow::setTextRenderType(QQuickWindow::NativeTextRendering);

    // Register embedded Poppins fonts
    const QStringList fontFiles{
        QStringLiteral(":/NpmMirror/assets/fonts/Poppins-Regular.ttf"),
        QStringLiteral(":/NpmMirror/assets/fonts/Poppins-Medium.ttf"),
        QStringLiteral(":/NpmMirror/assets/fonts/Poppins-SemiBold.ttf"),
        QStringLiteral(":/NpmMirror/assets/fonts/Poppins-Bold.ttf")
    };
    for (const QString& fontPath : fontFiles) {
        QFontDatabase::addApplicationFont(fontPath);
    }
    app.setFont(QFont(QStringLiteral("Poppins")));

    // 1. Infrastructure Layer
    const QString dbPath = QDir::current().filePath(QStringLiteral("npmMirrorCache.db"));
    NpmMirror::Infrastructure::SqlitePackageRepository repository(dbPath);
    NpmMirror::Infrastructure::JsonManifestProcessor manifestProcessor;
    NpmMirror::Infrastructure::NpmPackageDownloader downloader;
    NpmMirror::Infrastructure::BrotliCompressionService compressor(6);
    NpmMirror::Infrastructure::SftpRemoteUploader uploader;
    NpmMirror::Infrastructure::NpmLockfileTreeResolver treeResolver;

    // 2. Application Layer
    NpmMirror::Application::RepositoryResetService resetService(repository);
    NpmMirror::Application::MirrorWorkflowCoordinator coordinator(
        manifestProcessor,
        downloader,
        compressor,
        repository,
        uploader,
        &treeResolver);

    // 3. Presentation Layer
    NpmMirror::Presentation::ThemeManager themeManager;
    NpmMirror::Presentation::PackageListModel packageListModel;
    NpmMirror::Presentation::DashboardViewModel dashboardViewModel(
        coordinator,
        repository,
        uploader,
        resetService,
        packageListModel);
    dashboardViewModel.refreshCacheList();

    // 4. QML Engine (declared last so it destroys first)
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("themeManager"), &themeManager);
    engine.rootContext()->setContextProperty(QStringLiteral("packageListModel"), &packageListModel);
    engine.rootContext()->setContextProperty(QStringLiteral("dashboardViewModel"), &dashboardViewModel);

    const QUrl mainQmlUrl(QStringLiteral("qrc:/NpmMirror/qml/Main.qml"));
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreated,
        &app,
        [mainQmlUrl](QObject* obj, const QUrl& objUrl) {
            if (!obj && mainQmlUrl == objUrl) {
                QCoreApplication::exit(-1);
            }
        },
        Qt::QueuedConnection);

    engine.load(mainQmlUrl);
    return app.exec();
}