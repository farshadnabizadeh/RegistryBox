// Prevents this header file from being included multiple times in a single compilation unit,
// avoiding "redefinition" compiler errors.
#pragma once

// Imports Qt's UTF-16 string class so QString and QStringLiteral are available.
#include <QString>

// ==============================================================================
// Q1: What is a `namespace`?
//     A namespace is a declarative region (logical container) that groups related
//     types, functions, and variables under a unique name to prevent naming
//     collisions across large codebases or third-party libraries.
//     (For example, `NpmMirror::Domain::toString` won't collide with `std::to_string`.)
//
// Q2: Is `NpmMirror` a class that has a static method named `Domain`?
//     No. Neither `NpmMirror` nor `Domain` is a class, and nothing here is a static method.
//     `namespace NpmMirror::Domain` is C++17 nested namespace syntax—short for:
//         namespace NpmMirror {
//             namespace Domain { ... }
//         }
//     `Domain` is simply a child namespace nested inside the parent namespace `NpmMirror`.
//     Unlike classes, namespaces cannot be instantiated into objects and hold no runtime memory.
// ==============================================================================
namespace NpmMirror::Domain {

    // ==============================================================================
    // Q3: Is `PackageStatus` a class that you can instantiate into an object?
    //     (Asked because `class` appears after `enum`.)
    //     No. `enum class` (introduced in C++11) is a "Scoped Enumeration"—the keyword
    //     `class` here does NOT create a class with constructors, methods, or heap/stack
    //     objects. Instead, it enforces two strict type-safety rules over old C-style enums:
    //       1. Scoped names: You MUST qualify values (`PackageStatus::Pending`, not `Pending`).
    //       2. Strong typing: Values do NOT implicitly convert to `int`.
    //     Under the hood, a `PackageStatus` variable is simply a plain integer (defaulting
    //     to `int`, where Pending=0, Downloading=1, etc.), not an object instance.
    // ==============================================================================
    enum class PackageStatus {
        Pending,
        Downloading,
        Compressing,
        Completed,
        Failed
    };

    // ==============================================================================
    // Q4: What does `inline` mean?
    //     In modern C++, `inline` on a function defined in a `.h` header file primarily
    //     solves the One Definition Rule (ODR): it tells the linker, "Multiple `.cpp`
    //     files will #include this header and compile identical copies of this function—
    //     merge them instead of throwing a 'multiple definition' linker error."
    //     (Secondarily, it hints to the compiler that it may substitute the function body
    //     directly at the call site to avoid function-call overhead.)
    //
    // Q5: How is the input argument structured in `toString(PackageStatus status)`?
    //     - Parameter type: `PackageStatus` (passed by value, NOT by reference `&`).
    //       Because an `enum class` is just a tiny integer (4 bytes), copying it into a
    //       CPU register is faster than passing a memory pointer/reference.
    //     - Usage: You pass a scoped enumerator value, e.g.:
    //       `QString text = toString(PackageStatus::Downloading);`
    // ==============================================================================
    inline QString toString(PackageStatus status)
    {
        switch (status) {
        case PackageStatus::Pending:     return QStringLiteral("pending");
        case PackageStatus::Downloading: return QStringLiteral("downloading");
        case PackageStatus::Compressing: return QStringLiteral("compressing");
        case PackageStatus::Completed:   return QStringLiteral("completed");
        case PackageStatus::Failed:      return QStringLiteral("failed");
        }
        return QStringLiteral("pending");
    }

    // ==============================================================================
    // Q6: What is the return structure of `packageStatusFromString`, and what happens
    //     if you print it?
    //
    //     - Type vs. Value (Why the return type is `PackageStatus`, not `PackageStatus::Pending`):
    //       Think of `PackageStatus` like a TypeScript union type:
    //         type PackageStatus = "pending" | "downloading" | "compressing" | "completed" | "failed";
    //       In a function signature (`PackageStatus packageStatusFromString(...)`), C++
    //       requires the **Type** (`PackageStatus` — the set of all 5 allowed states),
    //       never a single **Value** (`PackageStatus::Pending`). Inside `{ ... }`, the
    //       function returns ONE bare value matching that type (e.g., `PackageStatus::Failed`),
    //       with no curly braces around it.
    //
    //     - Return structure in memory:
    //       It returns a single `PackageStatus` value by value—one of the 5 scoped enum
    //       constants (`Pending`, `Downloading`, `Compressing`, `Completed`, or `Failed`),
    //       stored in memory as a plain integer (0 to 4).
    //
    //     - What happens if you print it:
    //       * Standard `std::cout << status`: FAILS to compile! Because `enum class` is
    //         strongly typed and has no built-in stream operator (`operator<<`).
    //       * Explicit cast `std::cout << static_cast<int>(status)`: Prints its integer
    //         index (`0` for Pending, `1` for Downloading, `2` for Compressing, etc.).
    //       * Qt `qDebug() << status`: Prints `0`, `1`, etc. (unless `Q_ENUM` is registered
    //         in a `QObject`/`Q_NAMESPACE`, in which case it prints the enumerator name).
    //       * Readable text: Pass it back through `toString(status)` to print `"downloading"`.
    // ==============================================================================
    inline PackageStatus packageStatusFromString(const QString& value)
    {
        if (value == QStringLiteral("downloading")) return PackageStatus::Downloading;
        if (value == QStringLiteral("compressing")) return PackageStatus::Compressing;
        if (value == QStringLiteral("completed"))   return PackageStatus::Completed;
        if (value == QStringLiteral("failed"))      return PackageStatus::Failed;
        return PackageStatus::Pending;
    }
} // namespace NpmMirror::Domain