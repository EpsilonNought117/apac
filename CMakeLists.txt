# O---------------------------------------------------------------------------O
# |                                                                           |
# |            APAC - Arbitrary Precision Arithmetic and Computation          |
# |                                                                           |
# O---------------------------------------------------------------------------O

cmake_minimum_required(VERSION 3.26)

project(apac LANGUAGES C)

# --- Visual Studio parallel compilation ------------------------------------------------

if(CMAKE_GENERATOR MATCHES "^Visual Studio ")

    list(APPEND CMAKE_VS_GLOBALS
        "UseMultiToolTask=true"
        "EnforceProcessCountAcrossBuilds=true"
    )

endif()

# --- Build options --------------------------------------------------------------------

option(APAC_SHARED  "Build apac as a shared library"     OFF)
option(APAC_TESTS   "Build property tests"               OFF)
option(APAC_TUNE    "Build performance tuning utility"   OFF)

# --- Target architecture --------------------------------------------------------------

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)

    message(FATAL_ERROR "APAC requires a 64-bit target.")

endif()

string(TOLOWER "${CMAKE_SYSTEM_PROCESSOR}" cpu)

if(cpu MATCHES "^(x86_64|amd64|x64)$")

    set(default_arch x64)

elseif(cpu MATCHES "^(aarch64|arm64)$")

    set(default_arch arm64)

else()

    message(FATAL_ERROR
        "Unsupported processor: ${CMAKE_SYSTEM_PROCESSOR}"
    )

endif()

set(APAC_ARCH "${default_arch}" CACHE STRING "Target architecture")

set_property(CACHE APAC_ARCH PROPERTY STRINGS x64 arm64)

string(TOLOWER "${APAC_ARCH}" APAC_ARCH)

if(NOT APAC_ARCH MATCHES "^(x64|arm64)$")

    message(FATAL_ERROR
        "Invalid APAC_ARCH '${APAC_ARCH}'. Use x64 or arm64."
    )

endif()

# --- Compiler and assembler selection -------------------------------------------------

set(compiler   "${CMAKE_C_COMPILER_ID}")
set(assembler  ASM)

if(WIN32)

    if(MINGW)

        message(FATAL_ERROR
            "MinGW is unsupported, including GCC and Clang."
        )

    elseif(compiler STREQUAL "Clang")

        # clang-cl and manually selected clang must target the MSVC ABI.

        if(NOT CMAKE_C_SIMULATE_ID STREQUAL "MSVC")

            message(FATAL_ERROR
                "Clang must target the MSVC ABI. MinGW is unsupported."
            )

        endif()

        if(NOT CMAKE_C_COMPILER_FRONTEND_VARIANT MATCHES "^(MSVC|GNU)$")

            message(FATAL_ERROR
                "Unsupported Clang frontend. Use clang-cl or MSVC-targeting clang."
            )

        endif()

    elseif(NOT compiler STREQUAL "MSVC")

        message(FATAL_ERROR
            "Windows supports only MSVC, clang-cl and MSVC-targeting clang."
        )

    endif()

    if(APAC_ARCH STREQUAL "x64")

        set(assembler ASM_MASM)

    else()

        set(assembler ASM_MARMASM)

    endif()

elseif(APPLE)

    if(NOT compiler STREQUAL "AppleClang")

        message(FATAL_ERROR "macOS requires Apple Clang.")

    endif()

elseif(LINUX)

    if(NOT compiler MATCHES "^(GNU|Clang)$")

        message(FATAL_ERROR "Linux requires GCC or Clang.")

    endif()

else()

    message(FATAL_ERROR "Unsupported platform: ${CMAKE_SYSTEM_NAME}")

endif()

enable_language(${assembler})

# --- C11 compiler settings ------------------------------------------------------------

set(CMAKE_C_STANDARD           11)
set(CMAKE_C_STANDARD_REQUIRED  ON)
set(CMAKE_C_EXTENSIONS         OFF)

set(prefix_map "-ffile-prefix-map=${CMAKE_SOURCE_DIR}/=")

if(compiler STREQUAL "MSVC")

    set(prefix_map "/d1trimfile:${CMAKE_SOURCE_DIR}/")

elseif(WIN32 AND CMAKE_C_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")

    string(PREPEND prefix_map "/clang:")

endif()

add_compile_options("$<$<COMPILE_LANGUAGE:C>:${prefix_map}>")

# --- Library target -------------------------------------------------------------------

if(APAC_SHARED)

    add_library(apac SHARED)

    target_compile_definitions(apac
        PRIVATE   $<$<COMPILE_LANGUAGE:C>:APAC_BUILD_SHARED>
        INTERFACE $<$<COMPILE_LANGUAGE:C>:LIBAPAC_SHARED>
    )

else()

    add_library(apac STATIC)

endif()

target_include_directories(apac PUBLIC
    "$<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>"
)

target_compile_definitions(apac PRIVATE
    $<$<AND:$<COMPILE_LANGUAGE:C>,$<CONFIG:Release,RelWithDebInfo>>:APAC_DISABLE_ASSERT>
)

# --- Single-threaded sources ----------------------------------------------------------

set(st_funcs

    # MISCELLANEOUS

    "src/misc/apac_init_alloc.c"
    "src/misc/apac_init_cpu.c"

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

# --- Multi-threaded sources -----------------------------------------------------------

set(mt_funcs

)

target_sources(apac PRIVATE
    ${mt_funcs}
    ${st_funcs}
)

# --- x64 sources ----------------------------------------------------------------------

if(APAC_ARCH STREQUAL "x64")

    target_sources(apac PRIVATE
        "src/apn/x64/x64_hidden_funcs.h"

        "src/apn/x64/c_src/set.c"
        "src/apn/x64/c_src/cmp.c"
        "src/apn/x64/c_src/cpy.c"
        "src/apn/x64/c_src/is_zero.c"
        "src/apn/x64/c_src/ntt_avx_fma.c"
        "src/apn/x64/c_src/cpu_params.c"
    )

    if(WIN32)

        target_sources(apac PRIVATE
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

    else()

        target_sources(apac PRIVATE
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

# --- ARM64 sources --------------------------------------------------------------------

elseif(APAC_ARCH STREQUAL "arm64")

endif()

# --- Installation ---------------------------------------------------------------------

include(GNUInstallDirs)

install(TARGETS apac)
install(FILES include/apac.h TYPE INCLUDE)

# --- Property tests -------------------------------------------------------------------

enable_testing()

if(APAC_TESTS)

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

    foreach(test_src IN LISTS APAC_TEST_SOURCES)

        get_filename_component(test_name "${test_src}" NAME_WE)

        add_executable(${test_name} "${test_src}")

        target_link_libraries(${test_name} PRIVATE apac)
        target_include_directories(${test_name} PRIVATE src/header)

        add_test(
            NAME    ${test_name}
            COMMAND ${test_name}
        )

    endforeach()

endif()

# --- Tuning utility -------------------------------------------------------------------

if(APAC_TUNE)

    add_executable(apac_tune
        "tuning/apac_tune.c"
        "tuning/apac_utility.c"
    )

    target_link_libraries(apac_tune PRIVATE apac)

endif()