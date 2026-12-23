# APAC — Arbitrary Precision Arithmetic and Computation

**libapac** is a high-performance C11 library for arbitrary-precision arithmetic.

> **Development status:** APAC is under active development and far from an initial release. Only x86-64 is currently supported. ARM64 support is planned. MacOS support remains untested.

## Build Requirements

All platforms require **CMake 3.26 or later**, a supported C11 compiler and a 64-bit target.

| Platform | Requirements |
| - | - |
| Windows | MSVC, clang-cl or LLVM Clang targeting the MSVC ABI; Visual Studio Build Tools, Windows SDK and MASM |
| Linux | GCC or Clang, GAS or Clang's integrated assembler, and GNU Make or another compatible build system |
| macOS | Apple Clang and Xcode Command Line Tools |

On Windows, install the Visual Studio Clang component if using the `clang-cl-*` presets. Ninja is optional and recommended for faster manual builds. See Microsoft's [Build Tools installation guide](https://code.visualstudio.com/docs/cpp/config-msvc).

**MinGW toolchains (including GCC and Clang) are not supported.**

## CMake Presets

Presets are optional and follow the naming convention `<compiler>-<build-type>`.

| Platform | Compiler | Expected default generator |
| - | - | - |
| Windows | `msvc`, `clang-cl` | Visual Studio |
| Linux | `gcc`, `clang` | Unix Makefiles |
| macOS | `clang` | Unix Makefiles |

Available build types: `release`, `debug`, `relwithdebinfo`.

Each preset uses `build/<preset-name>` as its build directory. List available presets with:

```bash
cmake --list-presets
cmake --list-presets=build
ctest --list-presets
```

## CMake Options

Pass options during configuration using `-D<VARIABLE>=<VALUE>`.

| Variable | Description | Default |
| - | - | - |
| `APAC_ARCH` | Architecture-specific sources (`x64` or `arm64`) | Detected target architecture |
| `APAC_SHARED` | Build a shared instead of a static library | `OFF` |
| `APAC_TESTS` | Build correctness tests | `OFF` |
| `APAC_TUNE` | Build the algorithm threshold tuning utility | `OFF` |

`APAC_ARCH` does not configure cross-compilation or change the compiler's target architecture. ARM64 is not yet supported.

## Building

On Windows, use a Visual Studio Developer Command Prompt or Developer PowerShell.

The following commands apply to all platforms; substitute an appropriate preset name:

```bash
cmake --preset <preset-name>
cmake --build --preset <preset-name> --parallel
```

For example, use `msvc-release` on Windows.

### Manual Builds

Any compatible generator and supported compiler may be selected without presets. For example, using Ninja and clang-cl on Windows:

```powershell
cmake -S . -B build/custom -G Ninja -DCMAKE_C_COMPILER=clang-cl -DCMAKE_BUILD_TYPE=Release
cmake --build build/custom --parallel
```

For multi-configuration generators such as Visual Studio, use `--config Release` during the build instead of setting `CMAKE_BUILD_TYPE`.

## Testing

Enable tests during configuration with `-DAPAC_TESTS=ON`, then build the selected configuration.

The tests accept two environment variables:

| Variable | Description |
| - | - |
| `PRNG_SEED` | Hexadecimal PRNG seed |
| `ITERATIONS` | Number of randomized test iterations |

**Windows (PowerShell):**

```powershell
set "PRNG_SEED=<value-here>"
set "ITERATIONS=<value-here>"
```

**Linux/macOS:**

```bash
export PRNG_SEED=<value-here>
export ITERATIONS=<value-here>
```

Run the tests on any platform:

```bash
ctest --preset <preset-name> --output-on-failure --parallel
```

For manual builds, replace `--preset <preset-name>` with `--test-dir <build-directory>` and add `-C <build-type>` for multi-configuration generators.

CTest does not build test executables.

## Algorithm Threshold Tuning

`apac_tune` benchmarks algorithmic variants to determine optimal size thresholds for the target CPU. Enable it with `-DAPAC_TUNE=ON` and build before running.

```text
apac_tune <core_id> <seed>
```

`core_id` is the logical CPU index to which the main thread is pinned, and `seed` is a hexadecimal PRNG seed.

Example executable paths:

| Generator / platform | Command |
| - | - |
| Visual Studio | `./build/msvc-release/Release/apac_tune.exe 4 0xC0FFEE` |
| Ninja (Windows manual build) | `./build/custom/apac_tune.exe 4 0xC0FFEE` |
| Linux/macOS | `./build/clang-release/apac_tune 4 0xC0FFEE` |

On Windows, the utility disables turbo boost during tuning and restores the previous setting upon normal exit. On other platforms, users must manage CPU frequency settings manually.

> **Warning:** Forced termination may leave turbo boost disabled.

Tuning results are CPU micro-architecture specific. Run the utility on the intended deployment machine for best results.

## Installation

```bash
cmake --install build/<preset-name>
```

Add `--config Release` (or the appropriate configuration) for multi-configuration generators. Use `--prefix <install-directory>` to override `CMAKE_INSTALL_PREFIX`.

Only the public header (`apac.h`), library binary and Windows DLL import library (when applicable) are installed.

## Cleaning

```bash
# Remove compiled artifacts only
cmake --build --preset <preset-name> --target clean

# Remove one build configuration
cmake -E rm -rf build/<preset-name>

# Remove all build configurations
cmake -E rm -rf build
```

## Example Usage

```c
#include "apac.h"
#include <stdbool.h>

int main(void)
{
    /* MANDATORY: Initialize CPU detection and dispatch tables. */
    apac_init_cpu(false);

    /* OPTIONAL: Override the default C memory allocators. 
    
        apac_init_allocator(
            custom_malloc, 
            custom_realloc,
            custom_free, 
            context
        );

    */

    /* Library is ready for use. */

    return 0;
}
```