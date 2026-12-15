// ==============================================================================
// #pragma once
// Prevents this header file from being included more than once in the same
// translation unit (.cpp compilation). Because `PackageItem.h` is a core domain
// model included across repositories, services, and ViewModels, diamond #include
// paths will inevitably occur. Without `#pragma once`, the compiler would paste
// `struct PackageItem` twice and abort with a "redefinition" error.
// ==============================================================================
#pragma once

// ==============================================================================
// Header Includes
// - "domain/models/PackageStatus.h": Project-relative include (enabled by
//   `target_include_directories(... PRIVATE src)` in CMakeLists.txt) that imports
//   the `PackageStatus` scoped enum used for the `status` field below.
// - <QString>: Angle-bracket system/library include importing Qt's UTF-16 string
//   class for all text fields in this model.
// ==============================================================================
#include "domain/models/PackageStatus.h"
#include <QString>

// ==============================================================================
// Nested Namespace (C++17 syntax)
// Places `PackageItem` inside `NpmMirror::Domain` to isolate core business
// models from Presentation (ViewModels/QML) and Infrastructure (SQLite/HTTP).
// ==============================================================================
namespace NpmMirror::Domain {

// ==============================================================================
// struct PackageItem (Passive Data Transfer Object / Value Type)
// - Why `struct` instead of `class`: In C++, `struct` defaults to `public`
//   member access, whereas `class` defaults to `private`. By convention, `struct`
//   is used for plain data aggregates without encapsulated invariants or complex
//   lifecycle logic—allowing callers to read/write fields directly (e.g.,
//   `item.name = "react";`) without boilerplate getters/setters.
// - Default Member Initializer (`status = PackageStatus::Pending`): Guarantees
//   every newly constructed `PackageItem` starts in a valid `Pending` state even
//   if the caller omits `status` during initialization.
// - C++20 Defaulted Equality (`bool operator==(const PackageItem&) const = default;`):
//   Instructs the compiler to automatically generate both `==` and `!=` operators
//   by comparing every member variable in declaration order.
// ==============================================================================
struct PackageItem {
    QString name;
    QString requestedVersion;
    QString resolvedVersion;
    QString tarballUrl;
    QString localFilePath;
    QString compressedFilePath;
    PackageStatus status = PackageStatus::Pending;
    QString errorLog;

    bool operator==(const PackageItem&) const = default;
};

} // namespace NpmMirror::Domain