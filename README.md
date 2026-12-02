Updated `README.md` matching your C++20 / Qt6 / QML Clean Architecture project:

```markdown
# NpmVault

**RegistryBox(NpmVault)** is a C++20 and Qt6/QML desktop app for building offline NPM mirrors. It resolves `package.json` dependencies, downloads tarballs in parallel, compresses them with Brotli L6, caches metadata in SQLite, and deploys archives over SFTP, built with Clean Architecture and SOLID principles.

## Prerequisites (Ubuntu 22.04)

```bash
sudo apt-get update && sudo apt-get install -y \
  build-essential cmake pkg-config git libssl-dev nodejs npm \
  qt6-base-dev qt6-base-dev-tools qt6-declarative-dev \
  qml6-module-qtqml-workerscript \
  qml6-module-qtquick-controls \
  qml6-module-qtquick-layouts \
  qml6-module-qtquick-dialogs \
  qml6-module-qtquick-window \
  qml6-module-qtquick-templates \
  qml6-module-qt-labs-platform \
  qml6-module-qt-labs-folderlistmodel \
  libqt6sql6-sqlite \
  xdg-desktop-portal xdg-desktop-portal-gtk xdg-utils \
  thunar desktop-file-utils
sudo update-desktop-database
```

> **Note:** `brotli` (`v1.1.0`) and `libssh2` (`libssh2-1.11.1`) are fetched and built automatically via CMake `FetchContent`.

## Build & Run

```bash
cd /home/asus/core-directory/QT6
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
./build/MyQt6App
```

## Project Structure

```text
QT6/
├── CMakeLists.txt
├── .gitignore
├── README.md
├── assets/
│   ├── icon.webp
│   └── fonts/
├── qml/
│   ├── Main.qml
│   ├── components/
│   │   └── Sidebar.qml
│   └── screens/
│       ├── SyncScreen.qml
│       ├── DeployScreen.qml
│       └── CacheScreen.qml
└── src/
    ├── main.cpp
    ├── domain/
    │   ├── models/          # PackageStatus, PackageItem, PackageManifest, RemoteServerConfig
    │   └── interfaces/      # Pure virtual SOLID interfaces
    ├── application/         # MirrorWorkflowCoordinator, RepositoryResetService
    ├── infrastructure/
    │   ├── manifest/        # JsonManifestProcessor (QJsonDocument)
    │   ├── npm/             # NpmLockfileTreeResolver (QProcess), NpmPackageDownloader (QNetworkAccessManager)
    │   ├── compression/     # BrotliCompressionService (libbrotlienc L6)
    │   ├── network/         # SftpRemoteUploader (libssh2 + QTcpSocket)
    │   └── persistence/     # SqlitePackageRepository (Qt6::Sql)
    └── presentation/
        ├── ThemeManager.*   # Reactive Light/Dark palette
        ├── models/          # PackageListModel (QAbstractListModel)
        └── viewmodels/      # DashboardViewModel (MVVM + QtConcurrent)
```

## Features

- **Clean Architecture & SOLID** (Dependency Inversion, Interface Segregation, Single Responsibility)
- **C++20** (`std::optional`, designated initializers, RAII guards for C handles)
- **Transitive NPM Resolution** via `npm install --package-lock-only` (lockfile v1/v2/v3)
- **Parallel Download & Brotli L6 Compression** (`QThreadPool` + `QtConcurrent`)
- **SQLite Cache** (`npmMirrorCache.db`) with instant search filtering and full repository reset
- **SFTP Deployment** with connection testing and incremental `.br` upload
- **Reactive Qt6/QML UI** with Light/Dark theme switching and virtualized `ListView`
```
