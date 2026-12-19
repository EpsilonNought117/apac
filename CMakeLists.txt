# O---------------------------------------------------------------------------O
# |                                                                           |
# |            APAC - Arbitrary Precision Arithmetic and Computation          |
# |                                                                           |
# O---------------------------------------------------------------------------O

# --- CHECKS --------------------------------------------------------------------

cmake_minimum_required(VERSION 3.26)

project(apac)

enable_testing()

# Requires a 64-bit target architecture
if (NOT CMAKE_SIZEOF_VOID_P EQUAL 8)

    message(FATAL_ERROR
        "This project requires a 64-bit target architecture. "
        "Detected a ${CMAKE_SIZEOF_VOID_P}-byte pointer width."
    )

endif()

# Detect CPU ISA

string(TOLOWER "${CMAKE_SYSTEM_PROCESSOR}" APAC_SYSTEM_PROCESSOR)

if (APAC_SYSTEM_PROCESSOR MATCHES "^(x86_64|amd64|x64)$")

    set(APAC_SYSTEM_ARCH "x64")

elseif (APAC_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64)$")

    set(APAC_SYSTEM_ARCH "arm64")

else()

    message(FATAL_ERROR
        "Unsupported CPU ISA: ${CMAKE_SYSTEM_PROCESSOR}. "
        "Supported ISAs are x86-64/AMD64 and AArch64/ARM64."
    )

endif()

if (DEFINED APAC_ARCH)

    set(APAC_ARCH_WAS_SPECIFIED TRUE)

else()

    set(APAC_ARCH_WAS_SPECIFIED FALSE)

endif()

set(APAC_ARCH "${APAC_SYSTEM_ARCH}" CACHE STRING "Target architecture (x64 or arm64)")
set_property(CACHE APAC_ARCH PROPERTY STRINGS x64 arm64)

string(TOLOWER "${APAC_ARCH}" APAC_ARCH)

if (NOT APAC_ARCH MATCHES "^(x64|arm64)$")

    message(FATAL_ERROR "Unsupported APAC_ARCH: '${APAC_ARCH}'. Use x64 or arm64.")

endif()

set(APAC_CPU_IS_X64   FALSE)
set(APAC_CPU_IS_ARM64 FALSE)

if (APAC_ARCH STREQUAL "x64")

    set(APAC_CPU_IS_X64 TRUE)

else()

    set(APAC_CPU_IS_ARM64 TRUE)

endif()

message(STATUS "Selected APAC architecture: ${APAC_ARCH}")

# Detect platform and compiler

set(APAC_C11_COMPILER_IS_MSVC        FALSE)
set(APAC_C11_COMPILER_IS_CLANG_CL    FALSE)
set(APAC_C11_COMPILER_IS_APPLE_CLANG FALSE)
set(APAC_C11_COMPILER_IS_GCC_CLANG   FALSE)

if (WIN32)

    message(STATUS "Target platform: Windows")

    if (MINGW)

        message(FATAL_ERROR "Unsupported toolchain on Windows: MinGW (GCC/Clang). "
                            "Supported toolchains are MSVC, Visual Studio Clang-cl, "
                            "and non-MinGW LLVM Clang."
        )

    endif()

    if (NOT CMAKE_C_COMPILER_ID STREQUAL CMAKE_CXX_COMPILER_ID)

        message(FATAL_ERROR "The C and C++ compilers must use the same toolchain. "
                            "Detected C: ${CMAKE_C_COMPILER_ID}; "
                            "C++: ${CMAKE_CXX_COMPILER_ID}."
        )

    endif()

    if (CMAKE_C_COMPILER_ID STREQUAL "MSVC")

        set(APAC_C11_COMPILER_IS_MSVC TRUE)
        message(STATUS "Selected C11 compiler: MSVC (version ${CMAKE_C_COMPILER_VERSION})")

    elseif (CMAKE_C_COMPILER_ID STREQUAL "Clang")

        string(TOLOWER "${CMAKE_C_COMPILER_TARGET};${CMAKE_CXX_COMPILER_TARGET}" APAC_COMPILER_TARGET_LOWER)

        if (CMAKE_C_COMPILER_FRONTEND_VARIANT STREQUAL "GNU")

            execute_process(
                COMMAND "${CMAKE_C_COMPILER}" -dumpmachine
                OUTPUT_VARIABLE APAC_CLANG_C_TARGET
                OUTPUT_STRIP_TRAILING_WHITESPACE
                ERROR_QUIET
            )

            execute_process(
                COMMAND "${CMAKE_CXX_COMPILER}" -dumpmachine
                OUTPUT_VARIABLE APAC_CLANG_CXX_TARGET
                OUTPUT_STRIP_TRAILING_WHITESPACE
                ERROR_QUIET
            )

            string(TOLOWER "${APAC_CLANG_C_TARGET};${APAC_CLANG_CXX_TARGET}" APAC_CLANG_TARGET_LOWER)
            string(APPEND APAC_COMPILER_TARGET_LOWER ";${APAC_CLANG_TARGET_LOWER}")

        endif()

        file(REAL_PATH "${CMAKE_C_COMPILER}" APAC_CLANG_C_PATH)
        file(REAL_PATH "${CMAKE_CXX_COMPILER}" APAC_CLANG_CXX_PATH)
        file(TO_CMAKE_PATH "${APAC_CLANG_C_PATH}" APAC_CLANG_C_PATH)
        file(TO_CMAKE_PATH "${APAC_CLANG_CXX_PATH}" APAC_CLANG_CXX_PATH)
        string(TOLOWER "${APAC_CLANG_C_PATH};${APAC_CLANG_CXX_PATH}" APAC_CLANG_COMPILER_PATHS_LOWER)

        if (APAC_COMPILER_TARGET_LOWER MATCHES "mingw|windows-gnu" OR
            APAC_CLANG_COMPILER_PATHS_LOWER MATCHES "mingw")

            message(FATAL_ERROR "Unsupported toolchain on Windows: MinGW (GCC/Clang). "
                                "Use MSVC, clang-cl from Visual Studio Build Tools, or regular "
                                "non-MinGW LLVM Clang."
            )

        endif()

        if (CMAKE_C_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC" AND
            CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")

            # clang-cl must come from Visual Studio Build Tools.
            string(TOLOWER "${APAC_CLANG_C_PATH}" APAC_CLANG_C_PATH_LOWER)
            string(TOLOWER "${APAC_CLANG_CXX_PATH}" APAC_CLANG_CXX_PATH_LOWER)

            if (NOT APAC_CLANG_C_PATH_LOWER MATCHES "microsoft visual studio|/vc/tools/llvm/" OR
                NOT APAC_CLANG_CXX_PATH_LOWER MATCHES "microsoft visual studio|/vc/tools/llvm/")

                message(FATAL_ERROR "clang-cl must be the copy supplied by Visual Studio Build Tools. "
                                    "Detected compiler: ${CMAKE_C_COMPILER}"
                )

            endif()

            set(APAC_C11_COMPILER_IS_CLANG_CL TRUE)
            message(STATUS "Selected C11 compiler: Clang-cl (version ${CMAKE_C_COMPILER_VERSION})")

        elseif (CMAKE_C_COMPILER_FRONTEND_VARIANT STREQUAL "GNU" AND
                CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "GNU")

            set(APAC_C11_COMPILER_IS_GCC_CLANG TRUE)
            message(STATUS "Selected C11 compiler: LLVM Clang (GNU-style driver, version ${CMAKE_C_COMPILER_VERSION})")

        else()

            message(FATAL_ERROR "The C and C++ Clang drivers must both use either the MSVC or GNU-style frontend.")

        endif()

    else()

        message(FATAL_ERROR "Unsupported C11 compiler on Windows: ${CMAKE_C_COMPILER_ID}. "
                            "Supported compilers are MSVC, Visual Studio Clang-cl, "
                            "and non-MinGW LLVM Clang."
        )

    endif()

    if (APAC_CPU_IS_X64)

        message(STATUS "Target processor ISA: x86-64/AMD64")
        enable_language(ASM_MASM)

    elseif (APAC_CPU_IS_ARM64)

        message(STATUS "Target processor ISA: AArch64/ARM64")
        enable_language(ASM_MARMASM)

    else()

        message(FATAL_ERROR "Unsupported processor ISA on Windows: ${CMAKE_SYSTEM_PROCESSOR}. "
                            "Supported ISAs are x86-64/AMD64 and AArch64/ARM64."
        )

    endif()

elseif (APPLE)

    message(STATUS "Target platform: macOS")

    if (CMAKE_C_COMPILER_ID STREQUAL "AppleClang" AND
        CMAKE_CXX_COMPILER_ID STREQUAL "AppleClang")

        set(APAC_C11_COMPILER_IS_APPLE_CLANG TRUE)
        message(STATUS "Selected C11 compiler: Apple Clang (version ${CMAKE_C_COMPILER_VERSION})")

    else()

        message(FATAL_ERROR "Unsupported C11 compiler on macOS: ${CMAKE_C_COMPILER_ID}. "
                            "Only Apple Clang is supported."
        )

    endif()

    if (APAC_CPU_IS_X64 OR APAC_CPU_IS_ARM64)

        message(STATUS "Target processor ISA: ${CMAKE_SYSTEM_PROCESSOR}")
        enable_language(ASM)

    else()

        message(FATAL_ERROR "Unsupported processor ISA on macOS: ${CMAKE_SYSTEM_PROCESSOR}. "
                            "Supported ISAs are x86-64 and ARM64."
        )

    endif()

elseif (CMAKE_SYSTEM_NAME STREQUAL "Linux")

    message(STATUS "Target platform: Linux")

    if (CMAKE_C_COMPILER_ID STREQUAL "GNU" AND
        CMAKE_CXX_COMPILER_ID STREQUAL "GNU")

        set(APAC_C11_COMPILER_IS_GCC_CLANG TRUE)
        message(STATUS "Selected C11 compiler: GCC (version ${CMAKE_C_COMPILER_VERSION})")

    elseif (CMAKE_C_COMPILER_ID STREQUAL "Clang" AND
            CMAKE_CXX_COMPILER_ID STREQUAL "Clang")

        set(APAC_C11_COMPILER_IS_GCC_CLANG TRUE)
        message(STATUS "Selected C11 compiler: Clang (version ${CMAKE_C_COMPILER_VERSION})")

    else()

        message(FATAL_ERROR "Unsupported C11 compiler on Linux: ${CMAKE_C_COMPILER_ID}. "
                            "Supported compilers are GCC and Clang."
        )

    endif()

    if (APAC_CPU_IS_X64 OR APAC_CPU_IS_ARM64)

        message(STATUS "Target processor ISA: ${CMAKE_SYSTEM_PROCESSOR}")
        enable_language(ASM)

    else()

        message(FATAL_ERROR "Unsupported processor ISA on Linux: ${CMAKE_SYSTEM_PROCESSOR}. "
                            "Supported ISAs are x86-64 and AArch64/ARM64."
        )

    endif()

else()

    message(FATAL_ERROR "Unsupported target platform. "
                        "This project supports Windows, macOS and Linux only."
    )

endif()

# Validate the selected CMake configure preset

set(APAC_PRESET "" CACHE STRING "APAC configure preset")

if (NOT APAC_PRESET STREQUAL "")

    if (NOT APAC_PRESET MATCHES "^(msvc|clang|gcc)-(release|debug|relwithdebinfo)$")

        message(FATAL_ERROR "Unknown APAC preset: ${APAC_PRESET}")

    endif()

    set(APAC_PRESET_COMPILER "${CMAKE_MATCH_1}")
    set(APAC_PRESET_CONFIG   "${CMAKE_MATCH_2}")

    if (WIN32)

        if (NOT APAC_PRESET_COMPILER STREQUAL "msvc" AND
            NOT APAC_PRESET_COMPILER STREQUAL "clang")

            message(FATAL_ERROR "Preset '${APAC_PRESET}' is not supported on Windows. "
                                "Use an msvc-* or clang-* preset."
            )

        endif()

    elseif (APPLE)

        if (NOT APAC_PRESET_COMPILER STREQUAL "clang")

            message(FATAL_ERROR "Preset '${APAC_PRESET}' is not supported on macOS. "
                                "Only clang-* presets are supported."
            )

        endif()

    elseif (CMAKE_SYSTEM_NAME STREQUAL "Linux")

        if (NOT APAC_PRESET_COMPILER STREQUAL "gcc" AND
            NOT APAC_PRESET_COMPILER STREQUAL "clang")

            message(FATAL_ERROR "Preset '${APAC_PRESET}' is not supported on Linux. "
                                "Use a gcc-* or clang-* preset."
            )

        endif()

    endif()

    if (APAC_PRESET_CONFIG STREQUAL "release")

        set(APAC_EXPECTED_BUILD_TYPE "Release")

    elseif (APAC_PRESET_CONFIG STREQUAL "debug")

        set(APAC_EXPECTED_BUILD_TYPE "Debug")

    else()

        set(APAC_EXPECTED_BUILD_TYPE "RelWithDebInfo")

    endif()

    if (NOT CMAKE_BUILD_TYPE STREQUAL APAC_EXPECTED_BUILD_TYPE)

        message(FATAL_ERROR "Preset '${APAC_PRESET}' requires "
                            "CMAKE_BUILD_TYPE=${APAC_EXPECTED_BUILD_TYPE}, "
                            "but got '${CMAKE_BUILD_TYPE}'."
        )

    endif()

    if (APAC_PRESET_COMPILER STREQUAL "msvc" AND
        NOT APAC_C11_COMPILER_IS_MSVC)

        message(FATAL_ERROR "Preset '${APAC_PRESET}' requires MSVC (cl.exe). "
                            "Detected compiler: ${CMAKE_C_COMPILER_ID} (${CMAKE_C_COMPILER})."
        )

    elseif (APAC_PRESET_COMPILER STREQUAL "gcc" AND
            NOT CMAKE_C_COMPILER_ID STREQUAL "GNU")

        message(FATAL_ERROR "Preset '${APAC_PRESET}' requires GCC. "
                            "Detected compiler: ${CMAKE_C_COMPILER_ID} (${CMAKE_C_COMPILER})."
        )

    elseif (APAC_PRESET_COMPILER STREQUAL "clang")

        if (WIN32 AND
            NOT APAC_C11_COMPILER_IS_CLANG_CL AND
            NOT APAC_C11_COMPILER_IS_GCC_CLANG)

            message(FATAL_ERROR "Preset '${APAC_PRESET}' requires Clang. "
                                "Detected compiler: ${CMAKE_C_COMPILER_ID} (${CMAKE_C_COMPILER})."
            )

        elseif (APPLE AND NOT APAC_C11_COMPILER_IS_APPLE_CLANG)

            message(FATAL_ERROR "Preset '${APAC_PRESET}' requires Apple Clang. "
                                "Detected compiler: ${CMAKE_C_COMPILER_ID} (${CMAKE_C_COMPILER})."
            )

        elseif (CMAKE_SYSTEM_NAME STREQUAL "Linux" AND
                NOT CMAKE_C_COMPILER_ID STREQUAL "Clang")

            message(FATAL_ERROR "Preset '${APAC_PRESET}' requires Clang. "
                                "Detected compiler: ${CMAKE_C_COMPILER_ID} (${CMAKE_C_COMPILER})."
            )

        endif()

    endif()

endif()

# --- COMPILER ARGUMENTS ---------------------------------------------------------

if (APAC_C11_COMPILER_IS_MSVC)

    # MSVC (cl.exe)
    add_compile_options(
        $<$<COMPILE_LANGUAGE:C>:/d1trimfile:${CMAKE_SOURCE_DIR}/>
        $<$<COMPILE_LANGUAGE:C>:/std:c11>
    )

elseif (APAC_C11_COMPILER_IS_CLANG_CL)

    # clang-cl (MSVC-compatible driver)
    add_compile_options(
        $<$<COMPILE_LANGUAGE:C>:/clang:-ffile-prefix-map=${CMAKE_SOURCE_DIR}/=>
        $<$<COMPILE_LANGUAGE:C>:/std:c11>
    )

elseif (APAC_C11_COMPILER_IS_GCC_CLANG OR APAC_C11_COMPILER_IS_APPLE_CLANG)

    # GCC / Clang (Linux, Unix, macOS)
    add_compile_options(
        $<$<COMPILE_LANGUAGE:C>:-ffile-prefix-map=${CMAKE_SOURCE_DIR}/=>
        $<$<COMPILE_LANGUAGE:C>:-std=c11>
    )

endif()

# --- BUILD OPTIONS -------------------------------------------------------------

option(APAC_SHARED   "Build apac as a shared library"   OFF)
option(APAC_TESTS    "Build property tests"             OFF)
option(APAC_TUNE     "Build performance tuning utility" OFF)

# --- Single-Threaded C Sources -------------------------------------------------

set(st_c_sources

    # MISCELLANEOUS

    "src/misc/apac_init_alloc.c"
    "src/misc/apac_get_cpu_spec.c"

    # APN PUBLIC API

    "src/apn/commons/apn_add.c"
    "src/apn/commons/apn_sub.c"
    "src/apn/commons/apn_negate.c"
    "src/apn/commons/apn_mul.c"
    "src/apn/commons/apn_set.c"
    "src/apn/commons/apn_cpy.c"
    "src/apn/commons/apn_sqr.c"
    "src/apn/commons/apn_cmp.c"
    "src/apn/commons/apn_mul_one.c"
    "src/apn/commons/apn_addmul_one.c"
    "src/apn/commons/apn_submul_one.c"
    "src/apn/commons/apn_shift.c"
    "src/apn/commons/apn_is_zero.c"
    "src/apn/commons/apn_clamp.c"
    "src/apn/commons/apn_div.c"
    "src/apn/commons/apn_div_one.c"
    "src/apn/commons/apn_set_random.c"

    # APN HIDDEN FUNCS

    "src/apn/commons/basecase_div.c"
    "src/apn/commons/basecase_sqr.c"
    "src/apn/commons/basecase_mul.c"

    "src/apn/commons/dnc_div.c"
    "src/apn/commons/karatsuba_sqr.c"
    "src/apn/commons/karatsuba_mul.c"
    "src/apn/commons/ntt_mul.c"
    
    "src/apn/commons/ntt_scalar.c"
    "src/apn/commons/reduce_mod_p.c"
)

# --- Multi-Threaded C Sources --------------------------------------------------

set (mt_c_sources

)

# --- x64 specific sources ------------------------------------------------------

if (APAC_CPU_IS_X64)

    # Common C sources (always used on x64)
    set(x64_c_sources

        "src/apn/x64/c_src/set.c"
        "src/apn/x64/c_src/cmp.c"
        "src/apn/x64/c_src/cpy.c"
        "src/apn/x64/c_src/is_zero.c"
        "src/apn/x64/c_src/ntt_avx_fma.c"
        "src/apn/x64/c_src/cpu_params.c"
    )

    # ABI-specific assembly sources
    if (WIN32)

        message(STATUS "Using MS-ABI x86-64 assembly sources")

        set(x64_asm_sources
        
            "src/apn/x64/asm_src/ms_abi/add_sub_n.asm"
            "src/apn/x64/asm_src/ms_abi/add_sub_one.asm"
            "src/apn/x64/asm_src/ms_abi/mul_bc.asm"
            "src/apn/x64/asm_src/ms_abi/mul_one.asm"
            "src/apn/x64/asm_src/ms_abi/addmul_one.asm"
            "src/apn/x64/asm_src/ms_abi/submul_one.asm"
            "src/apn/x64/asm_src/ms_abi/sqr_bc.asm"
            "src/apn/x64/asm_src/ms_abi/neg.asm"
            "src/apn/x64/asm_src/ms_abi/lshift_lt64.asm"
            "src/apn/x64/asm_src/ms_abi/rshift_lt64.asm"
        )
    
    elseif (APPLE OR LINUX)

        message(STATUS "Using SysV-ABI x86-64 assembly sources")

        set(x64_asm_sources

            "src/apn/x64/asm_src/sysv_abi/add_sub_n.s"
            "src/apn/x64/asm_src/sysv_abi/add_sub_one.s"
            "src/apn/x64/asm_src/sysv_abi/mul_bc.s"
            "src/apn/x64/asm_src/sysv_abi/mul_one.s"
            "src/apn/x64/asm_src/sysv_abi/addmul_one.s"
            "src/apn/x64/asm_src/sysv_abi/submul_one.s"
            "src/apn/x64/asm_src/sysv_abi/sqr_bc.s"
            "src/apn/x64/asm_src/sysv_abi/neg.s"
            "src/apn/x64/asm_src/sysv_abi/lshift_lt64.s"
            "src/apn/x64/asm_src/sysv_abi/rshift_lt64.s"
        )

    endif()

    set(isa_sources "src/apn/x64/x64_hidden_funcs.h" ${x64_c_sources} ${x64_asm_sources})

# --- AArch64/ARM64 specific sources --------------------------------------------------

elseif (APAC_CPU_IS_ARM64)

endif()

# --- BUILDING DLL/STATIC -------------------------------------------------------

set(apac_sources ${mt_c_sources} ${st_c_sources} ${isa_sources})

if(APAC_SHARED)

    add_library(apac SHARED ${apac_sources})

    target_compile_definitions(apac PRIVATE $<$<COMPILE_LANGUAGE:C>:APAC_BUILD_SHARED>)
    
else()

    add_library(apac STATIC ${apac_sources})

endif()

set(apac_target apac)

target_compile_definitions(${apac_target} PRIVATE
    "$<$<AND:$<COMPILE_LANGUAGE:C>,$<OR:$<CONFIG:Release>,$<CONFIG:RelWithDebInfo>>>:APAC_DISABLE_ASSERT>"
)

# --- INSTALL -------------------------------------------------------------------

include(GNUInstallDirs)

install(TARGETS ${apac_target}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(FILES "${PROJECT_SOURCE_DIR}/include/apac.h"
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

# --- APAC TESTS ----------------------------------------------------------------

if (APAC_TESTS)

    message(STATUS "Building APAC tests")

    set(APAC_TEST_SOURCES

        "tests/test_apn_set.c"
        "tests/test_apn_cpy.c"
        "tests/test_apn_cmp.c"
        "tests/test_apn_is_zero.c"

        "tests/test_apn_add_one.c"
        "tests/test_apn_add_n.c"
        "tests/test_apn_add.c"

        "tests/test_apn_sub_one.c"
        "tests/test_apn_sub_n.c"
        "tests/test_apn_sub.c"
        
        "tests/test_apn_neg.c"

        "tests/test_apn_lshift.c"
        "tests/test_apn_rshift.c"
    
        "tests/test_apn_mul_one.c"
        "tests/test_apn_addmul_one.c"
        "tests/test_apn_submul_one.c"
        "tests/test_apn_div_one.c"
        
        "tests/test_apn_mul_n.c"
        "tests/test_apn_sqr.c"
        "tests/test_apn_mul.c"    
        "tests/test_apn_div.c"
    )

    foreach(test_src ${APAC_TEST_SOURCES})

        get_filename_component(test_name ${test_src} NAME_WE)

        add_executable(${test_name}
            ${test_src}
        )

        target_link_libraries(${test_name} PRIVATE
            ${apac_target}
        )

        if(APAC_SHARED)
            target_compile_definitions(${test_name} PRIVATE
                $<$<COMPILE_LANGUAGE:C>:LIBAPAC_SHARED>
            )
        endif()

        target_include_directories(${test_name} PRIVATE
            ${PROJECT_SOURCE_DIR}/include
            ${PROJECT_SOURCE_DIR}/src/header
        )

        add_test(
            NAME ${test_name}
            COMMAND ${test_name}
        )

    endforeach()

endif()

# --- APN TUNING ----------------------------------------------------------------

if (APAC_TUNE)

    message(STATUS "Building tuning utility")

    add_executable(apac_tune
        "tuning/apac_tune.c"
        "tuning/apac_utility.c"
    )

    if(APAC_SHARED)
        target_compile_definitions(apac_tune PRIVATE
            $<$<COMPILE_LANGUAGE:C>:LIBAPAC_SHARED>
        )
    endif()

    target_link_libraries(apac_tune PRIVATE ${apac_target})

    target_include_directories(apac_tune PRIVATE
        ${CMAKE_SOURCE_DIR}/include
    )

endif()