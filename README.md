# APAC — Arbitrary Precision Arithmetic and Computation

**libapac** is a free, high-performance C11 library for arbitrary-precision arithmetic.

> **Development status**
> - The library is currently under active development and far from an initial release.
> - Only x86-64 CPUs are currently supported.
> - ARM64 support is planned for a future release.

---

## Build Requirements

### Common Requirements
- **CMake 3.26 or later** (all supported platforms).

### Windows
- 64-bit Windows.
- MSVC (`cl.exe`), Visual Studio Clang-cl, or LLVM Clang.
- MASM (Microsoft Macro Assembler).
- Visual Studio Build Tools and the Windows SDK.
- Ninja (recommended for faster build times; Visual Studio's default generator works too).

See Microsoft's guide to [installing Visual Studio Build Tools for VSCode](https://code.visualstudio.com/docs/cpp/config-msvc) for installation instructions.

> **Note:** MinGW toolchains and their compilers (GCC and MinGW Clang) are not supported.

### Linux
- 64-bit Linux (x86-64).
- GCC or Clang.
- GAS (GNU Assembler) or Clang's integrated assembler.
- GNU Make or another supported build system.

### macOS
- 64-bit macOS.
- Apple Clang and Xcode Command Line Tools.

> **Note:** macOS support has not yet been tested.

---

## CMake Presets

APAC provides predefined CMake presets for each supported compiler toolchain and build configuration.

### Available Compiler Toolchains

| Platform | Available toolchains |
|---|---|
| Windows | `msvc`, `clang` |
| Linux | `gcc`, `clang` |
| macOS | `clang` (Apple Clang) |

### Preset Naming Convention

Presets follow this naming convention:

```text
<compiler-toolchain>-<build-type>
```

The supported build types are:

- `release`
- `debug`
- `relwithdebinfo`

For example, `msvc-release` selects the MSVC toolchain with Release configuration, while `clang-debug` selects Clang with Debug configuration.

To list the available configure presets on the current platform:

```bash
cmake --list-presets
```

Build and test presets can also be listed using:

```bash
cmake --list-presets=build
ctest --list-presets
```

Each preset uses its own build directory under `build/`, named after the preset.

CMake uses the platform's default generator unless explicitly overridden with `-G` during configuration.

---

## CMake Options

The following CMake cache variables control the library configuration and optional build components. They can be specified during configuration using `-D<VARIABLE>=<VALUE>`.

| Variable | Description | Default |
|---|---|---|
| `APAC_ARCH` | Target architecture (`x64` or `arm64`). Defaults to the detected system architecture. | System architecture |
| `APAC_SHARED` | Build libapac as a shared library instead of a static library. | `OFF` |
| `APAC_TESTS` | Build correctness tests. | `OFF` |
| `APAC_TUNE` | Build the performance tuning utility. | `OFF` |

### APAC_ARCH

Controls which architecture-specific sources are selected.

Supported values are `x64` and `arm64`. If unspecified, the architecture is detected automatically.

```bash
cmake --preset gcc-release -DAPAC_ARCH=x64
```

> Note: Currently `arm64` builds are not supported.

### APAC_SHARED

Controls whether libapac is built as a static or shared library.

- `OFF`: Static library.
- `ON`: Shared library.

---

# Building libapac

## Windows

Open a Visual Studio Developer Command Prompt or Developer PowerShell so that the compiler, linker, MASM, and Windows SDK tools are available.

Example using MSVC Release:

```powershell
# Configure
cmake --preset msvc-release

# Build
cmake --build --preset msvc-release --parallel 8
```

Other build types and the Clang toolchain are available through their corresponding presets.

## Linux

Install the required compiler and build tools. For example, on Fedora:

```bash
sudo dnf install gcc gcc-c++ clang cmake make
```

Example using GCC Release:

```bash
# Configure
cmake --preset gcc-release

# Build
cmake --build --preset gcc-release --parallel 8
```

Clang and the other build types are available through their corresponding presets.

## macOS

Install Xcode Command Line Tools and CMake:

```bash
xcode-select --install
brew install cmake
```

Example using Apple Clang Release:

```bash
# Configure
cmake --preset clang-release

# Build
cmake --build --preset clang-release --parallel 8
```

The other build types are also available.

> **Note:** macOS support has not yet been tested.

---

# Testing

APAC includes dedicated correctness tests for arbitrary-precision operations. These tests cover a range of operand sizes and edge cases and are intended to be run after modifications to arithmetic algorithms or assembly routines.

Testing is disabled by default. Enable it during configuration using `-DAPAC_TESTS=ON`.

After configuring and building with tests enabled, run the registered tests using CTest.

### Windows

```powershell
$env:PRNG_SEED = "0xC0FFEE"
$env:ITERATIONS = "16384"

ctest --preset msvc-release --output-on-failure --parallel 8
```

### Linux

```bash
PRNG_SEED=0xC0FFEE ITERATIONS=16384 \
ctest --preset gcc-release --output-on-failure --parallel 8
```

### macOS

```bash
PRNG_SEED=0xC0FFEE ITERATIONS=16384 \
ctest --preset clang-release --output-on-failure --parallel 8
```

### Test Environment Variables

| Variable | Description |
|---|---|
| `PRNG_SEED` | Hexadecimal seed for the pseudo-random number generator. |
| `ITERATIONS` | Number of iterations used for randomized testing. |

CTest does not build the test executables. Always build the selected preset before running the tests.

---

# Algorithm Threshold Tuning

APAC includes `apac_tune`, a utility that benchmarks different algorithmic variants (e.g. Karatsuba multiplication) to determine optimal size thresholds for the target CPU.

The tuning utility is disabled by default. Enable it during configuration using `-DAPAC_TUNE=ON`.

After configuring and building with tuning enabled, run the executable with:

```text
apac_tune <core_id> <seed>
```

- `core_id`: Logical CPU core index to which the tuning process's main thread will be pinned.
- `seed`: Hexadecimal PRNG seed used to generate benchmark operands.

### Windows

```powershell
# Visual Studio generator (Build Tools)
.\build\msvc-release\Release\apac_tune.exe 4 0xC0FFEEC0DE

# Ninja generator
.\build\msvc-release\apac_tune.exe 4 0xC0FFEEC0DE
```

### Linux

```bash
./build/gcc-release/apac_tune 4 0xC0FFEEC0DE
```

### macOS

```bash
./build/clang-release/apac_tune 4 0xC0FFEEC0DE
```

### Turbo Boost Handling

On **Windows**, `apac_tune` automatically disables CPU turbo boost using operating system APIs for the duration of the tuning run and restores it upon normal program exit.

> **Warning:** Terminating `apac_tune` prematurely (e.g. through forced termination) may prevent turbo boost from being re-enabled. In such cases, the user may need to manually re-enable turbo boost or run the tuning utility again and allow it to terminate normally. Rebooting the system might also re-enable turbo boost.

On **non-Windows platforms**, turbo boost control is not performed by `apac_tune`. Users must manually disable frequency scaling or turbo features to obtain stable and accurate benchmark results.

**Note:** Tuning results are specific to CPU micro-architectures. For best performance, run `apac_tune` on the same machine where libapac will be deployed.

---

# Installation

After building libapac, install it using:

```bash
cmake --install build/<preset-name>
```

APAC installs only the following:

1. `apac.h` — the public API header.
2. The library binary:
   - Windows: `.lib` or `.dll`.
   - Linux: `.a` or `.so`.
   - macOS: `.a` or `.dylib`.
3. The Windows DLL import library (`.lib`) when building a shared library.

Test executables, `apac_tune`, internal headers, and source files are not installed.

By default, CMake installs to the configured `CMAKE_INSTALL_PREFIX`. You can optionally specify a different installation directory using `--prefix`:

```bash
cmake --install build/gcc-release --prefix "$HOME/local/apac"
```

---

# Cleaning Build Directories

Each preset has its own independent build directory.

To completely remove a particular build configuration:

```bash
cmake -E rm -rf build/gcc-release
```

To remove all build configurations:

```bash
cmake -E rm -rf build
```

This removes the CMake cache, generated build-system files, object files, libraries, and executables without modifying the source tree.

To remove only compiled artifacts while retaining the configuration:

```bash
cmake --build --preset gcc-release --target clean
```

---

# Example Usage

Before using any APAC routines, the library must be initialized to perform CPU feature detection and set up optimized dispatch tables.

```c
#include "apac.h"

int main(void)
{
    /*
        MANDATORY:
        Initialize CPU detection and optimized dispatch tables.
        This must be called before using any other library functionality.
    */
    apac_init_cpu(false);

    /*
        OPTIONAL:
        Initialize custom memory allocators.

        If omitted, the library uses libc malloc and friends.
    */
    apac_init_allocator(
        /* custom malloc here  */,
        /* custom realloc here */,
        /* custom free here    */,
        /* context buffer here */
    );

    /* Library is now ready for use. */
}
```