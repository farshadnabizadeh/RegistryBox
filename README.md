# My Qt6 Desktop Application

A minimal Qt6 + C++ desktop application built with CMake.

## Prerequisites (Ubuntu 22.04)

```bash
sudo apt-get update
sudo apt-get install -y \
  build-essential cmake ninja-build pkg-config git \
  qt6-base-dev qt6-base-dev-tools qt6-tools-dev \
  qt6-declarative-dev qt6-svg-dev qt6-image-formats-dev qt6-x11extras-dev
```

## Build

```bash
cd /home/asus/core-directory/QT6
cmake -S . -B build -G Ninja
cmake --build build
```

## Run

```bash
./build/MyQt6App
```

## Project structure

```
QT6/
├── CMakeLists.txt      # CMake build configuration
├── main.cpp            # Application entry point
├── mainwindow.h        # MainWindow class declaration
├── mainwindow.cpp      # MainWindow class implementation
└── build/              # Build directory (generated)
```

## Features

- Qt6 Widgets (window, button, label)
- C++17
- CMake AUTOMOC/AUTORCC/AUTOUIC
- Fusion application style
- Signal/slot connection with a lambda
