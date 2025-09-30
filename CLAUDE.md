# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

Cemu is a Wii U emulator written in C++ that runs on Windows, Linux, and macOS. The project emulates the Wii U's Espresso CPU (PowerPC-based, big-endian, 32-bit) and Latte GPU (AMD GCN-based), along with the entire Cafe OS system.

## Build Commands

### Initial Setup
```bash
git clone --recursive https://github.com/cemu-project/Cemu
cd Cemu
```

### Windows (Visual Studio 2022)
```bash
# Open the Cemu directory in Visual Studio
# Project -> Configure CMake (wait for completion)
# Build from Visual Studio
```

### Linux (Release)
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=release -DCMAKE_C_COMPILER=/usr/bin/clang -DCMAKE_CXX_COMPILER=/usr/bin/clang++ -G Ninja
cmake --build build
```

### Linux (Debug)
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=debug -DCMAKE_C_COMPILER=/usr/bin/clang -DCMAKE_CXX_COMPILER=/usr/bin/clang++ -G Ninja
cmake --build build
```

### macOS
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=release -DCMAKE_OSX_ARCHITECTURES=x86_64 -G Ninja
cmake --build build
./bin/Cemu_release  # Run the executable
```

### After git pull
```bash
git pull --recurse-submodules
# Delete CMakeCache.txt if CMake complains, then rebuild
```

## Code Architecture

### Major Components

**Cafe/** - Wii U system emulation (Cafe OS)
- `HW/Espresso/` - PowerPC CPU emulation with interpreter and JIT recompiler (x64 and AArch64 backends)
- `HW/Latte/` - AMD Latte GPU emulation with OpenGL and Vulkan renderers
- `OS/` - High-Level Emulation (HLE) of Cafe OS modules (RPL libraries like coreinit.rpl, gx2.rpl)
- `Filesystem/` - Virtual filesystem supporting WUD/WUX disc images, WUA archives, WUHB homebrew
- `IOSU/` - I/O Supervisor Unit emulation (security/system services)

**gui/** - wxWidgets-based user interface

**input/** - Controller backends (SDL, DirectInput, XInput, HIDAPI for Wiimotes)

**audio/** - Audio backends (Cubeb, DirectAudio, XAudio)

**config/** - Configuration management

**Common/** - Shared utilities and core types

### Key Architectural Details

- **Endianness**: The emulated Espresso CPU is big-endian 32-bit, while host is little-endian 64-bit. Use `uint32be`, `uint16be`, etc. types in HLE code. Use `MEMPTR<T>` for pointers in guest memory space.

- **HLE System**: Each Cafe OS module (e.g., coreinit.rpl) has a corresponding namespace. Functions are exported using `cafeExportRegister()` or `cafeExportRegisterFunc()` to make them callable from emulated code.

- **Recompiler**: Uses IML (Intermediate Language) for PPC-to-host translation with backends for x64 (BackendX64) and AArch64 (BackendAArch64).

- **Graphics**: Latte GPU commands are translated to OpenGL or Vulkan. Shader translation from AMD GCN bytecode to GLSL/SPIR-V happens in `Cafe/HW/Latte/`.

## Coding Style

### Naming Conventions
- Class member variables: `m_` prefix (e.g., `m_audioVolume`)
- Static class variables: `s_` prefix (e.g., `s_instance`)
- Functions/classes: PascalCase (e.g., `SetActive`, `MyClass`)
- Variables: camelCase (e.g., `myVariable`)

### Types
Use Cemu's fixed-width types: `uint8`, `sint8`, `uint16`, `sint16`, `uint32`, `sint32`, `uint64`, `sint64`
Avoid standard C types (`int`, `long`) except when interfacing with external libraries
For big-endian types in HLE code: `uint32be`, `uint16be`, etc.

### Brackets
Place curly brackets on their own line:
```cpp
void FooBar()
{
    if (m_hasFoo)
    {
        // code
    }
}
```

Short lambdas can be on one line. Single-statement `if` can omit brackets.

### Formatting
- Use `fmt::format()` for string formatting, not sprintf
- Use `cemuLog_log(LogType::Force, "message {}", value)` for logging
- Strings are UTF-8 encoded `std::string`
- Helper functions: `_pathToUtf8()`, `_utf8ToPath()`, `to_wxString()`, `wxString::utf8_string()`

### HLE Code Example
```cpp
namespace coreinit
{
    uint32 OSGetCoreCount()
    {
        return Espresso::CORE_COUNT;
    }

    void Init()
    {
        cafeExportRegister("coreinit", OSGetCoreCount, LogType::CoreinitThread);
    }
}
```

## CMake Configuration Flags

Common flags (pass during cmake configure):
- `ENABLE_VCPKG=ON` - Use vcpkg for dependencies (default ON)
- `ENABLE_VULKAN=ON/OFF` - Vulkan backend
- `ENABLE_OPENGL=ON/OFF` - OpenGL backend
- `ENABLE_SDL=ON/OFF` - SDL controller support
- `ENABLE_DISCORD_RPC=ON/OFF` - Discord Rich Presence
- `CEMU_CXX_FLAGS="flags"` - Custom compiler flags (e.g., `-march=native`)

Example:
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=release -DENABLE_VULKAN=OFF -G Ninja
```

## Important Files

- `src/main.cpp` - Entry point
- `src/Cafe/CafeSystem.h` - Main emulation system interface
- `src/Cafe/HW/Espresso/Recompiler/PPCRecompiler.h` - JIT recompiler
- `src/Cafe/HW/Latte/Core/Latte.h` - GPU emulation core
- `CODING_STYLE.md` - Detailed style guidelines (must follow for PRs)
- `BUILD.md` - Full build instructions with troubleshooting

## Testing & Running

The built executable is in `bin/` directory:
- Windows: `bin/Cemu_release.exe` or `bin/Cemu_debug.exe`
- Linux/macOS: `bin/Cemu_release` or `bin/Cemu_debug`

## Version Control

- Requires C++20 compiler (Clang 15+, or recent GCC/MSVC)
- Always use `.clang-format` for formatting (don't reformat entire files in PRs)
- Pull requests should follow CODING_STYLE.md guidelines|

## 语言要求
- 默认使用简体中文进行沟通，除非用户明确要求使用其他语言。
