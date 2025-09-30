# Repository Guidelines

## Project Structure & Module Organization
- `src/` hosts the core emulator; subdirectories like `Cafe/`, `Common/`, `gui/`, `audio/`, `input/`, and `config/` isolate OS emulation, shared runtime, UI, device backends, and settings components.
- `dependencies/` tracks third-party code through git submodules and vcpkg; refresh with `git submodule update --init --recursive` and avoid editing vendors in place.
- CMake tooling lives in `cmake/`, reusable assets and packaging scripts sit under `dist/` and `src/resource/`, and build outputs are staged in `bin/` (release artifacts) and `out/` (IDE intermediates).

## Build, Test, and Development Commands
- After cloning, run `git submodule update --init --recursive` to ensure dependency trees are in sync.
- Typical native build: `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -G Ninja` (Linux/macOS) or `cmake -S . -B build -G "Visual Studio 17 2022"` (Windows), followed by `cmake --build build --config Release`.
- For debug work swap to `-DCMAKE_BUILD_TYPE=Debug` or `--config Debug`; scripts in `dist/linux/` and `src/resource/` produce AppImage/Dmg/NSIS installers once the build tree is populated.

## Coding Style & Naming Conventions
- Format C++ with the bundled `.clang-format`; the profile enforces tab indentation (`UseTab: Always`, width 4) and Allman-style braces.
- Prefix member fields with `m_`, statics with `s_`, and keep identifiers in camel case; prefer Cemu fixed-width aliases (`uint32`, `sint64`) to STL typedefs.
- Use `fmt::format` for logging via `cemuLog_log`, keep strings UTF-8, and rely on existing helper conversions when bridging to `wxString` or filesystem paths.

## Testing Guidelines
- The project does not ship first-party unit tests; verify changes by running the built emulator against representative titles and noting regressions or performance deltas.
- When diagnosing backend changes, you can configure with `cmake -S . -B build -DBUILD_TESTS=ON` to compile dependency self-tests (e.g., cubeb) and execute them using `ctest --output-on-failure` from the build directory.
- Record tested platforms, GPU drivers, and game IDs in your change description.

## Commit & Pull Request Guidelines
- Follow the existing history pattern: `subsystem: imperative summary` (e.g., `UI: fix sorting after style switch`); keep subjects under 72 characters and group related work per commit.
- Run clang-format only on touched hunks, ensure builds succeed on your target platform, and cite any toggled CMake flags or scripts used.
- Pull requests should include a concise overview, reproduction or validation notes, linked issues, and screenshots or videos for UI-facing updates before requesting review.

## 语言要求
- 默认使用简体中文进行沟通，除非用户明确要求使用其他语言。



