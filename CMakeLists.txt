# ==============================================================================
# 1. cmake_minimum_required(...)
# ==============================================================================
cmake_minimum_required(VERSION 3.22)

# ==============================================================================
# 2. project(...)
# NOTE: Both CXX and C are enabled because third-party C libs (brotli, libssh2)
#       require a C compiler during FetchContent build.
# ==============================================================================
project(MyQt6App VERSION 0.1 LANGUAGES CXX C)

# ==============================================================================
# 3. C++20 Standard Enforcement
# ==============================================================================
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ==============================================================================
# 4. Qt6 Modules
# ==============================================================================
find_package(Qt6 REQUIRED COMPONENTS Quick QuickControls2 Sql Network Concurrent Widgets)

# ==============================================================================
# 5. Qt Standard Project Setup (Qt 6.2 compatible)
# ==============================================================================
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# ==============================================================================
# 6. Third-Party Dependencies (FetchContent)
# ==============================================================================
include(FetchContent)

FetchContent_Declare(
    brotli
    GIT_REPOSITORY https://github.com/google/brotli.git
    GIT_TAG        v1.1.0
)
set(BROTLI_DISABLE_TESTS ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(brotli)

FetchContent_Declare(
    libssh2
    GIT_REPOSITORY https://github.com/libssh2/libssh2.git
    GIT_TAG        libssh2-1.11.1
)
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(libssh2)

# ==============================================================================
# 7. Executable Target & Source Files
# ==============================================================================
qt_add_executable(MyQt6App
    src/main.cpp
    src/domain/models/PackageStatus.h
    src/domain/models/PackageItem.h
    src/domain/models/PackageManifest.h
    src/domain/models/RemoteServerConfig.h
    src/domain/interfaces/IManifestProcessor.h
    src/domain/interfaces/IDependencyTreeResolver.h
    src/domain/interfaces/IPackageDownloader.h
    src/domain/interfaces/ICompressionService.h
    src/domain/interfaces/IRemoteUploader.h
    src/domain/interfaces/IPackageRepository.h
    src/infrastructure/manifest/JsonManifestProcessor.h
    src/infrastructure/manifest/JsonManifestProcessor.cpp
    src/infrastructure/npm/NpmLockfileTreeResolver.h
    src/infrastructure/npm/NpmLockfileTreeResolver.cpp
    src/infrastructure/npm/NpmPackageDownloader.h
    src/infrastructure/npm/NpmPackageDownloader.cpp
    src/infrastructure/compression/BrotliCompressionService.h
    src/infrastructure/compression/BrotliCompressionService.cpp
    src/infrastructure/network/SftpRemoteUploader.h
    src/infrastructure/network/SftpRemoteUploader.cpp
    src/infrastructure/persistence/SqlitePackageRepository.h
    src/infrastructure/persistence/SqlitePackageRepository.cpp
    src/application/RepositoryResetService.h
    src/application/RepositoryResetService.cpp
    src/application/MirrorWorkflowCoordinator.h
    src/application/MirrorWorkflowCoordinator.cpp
    src/presentation/ThemeManager.h
    src/presentation/ThemeManager.cpp
    src/presentation/models/PackageListModel.h
    src/presentation/models/PackageListModel.cpp
    src/presentation/viewmodels/DashboardViewModel.h
    src/presentation/viewmodels/DashboardViewModel.cpp
)

# ==============================================================================
# 8. Include Directories
# ==============================================================================
target_include_directories(MyQt6App PRIVATE src)

# ==============================================================================
# 9. QML Module & Embedded Resources
# ==============================================================================
qt_add_qml_module(MyQt6App
    URI NpmMirror
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/components/Sidebar.qml
        qml/screens/SyncScreen.qml
        qml/screens/DeployScreen.qml
        qml/screens/CacheScreen.qml
    RESOURCES
        assets/icon.webp
        assets/fonts/Poppins-Regular.ttf
        assets/fonts/Poppins-Medium.ttf
        assets/fonts/Poppins-SemiBold.ttf
        assets/fonts/Poppins-Bold.ttf
)

# ==============================================================================
# 10. Link Libraries
# ==============================================================================
target_link_libraries(MyQt6App PRIVATE
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Sql
    Qt6::Network
    Qt6::Concurrent
    Qt6::Widgets
    brotlienc
    libssh2::libssh2
)