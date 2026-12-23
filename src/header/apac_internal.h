#ifndef APAC_INTERNAL_H
#define APAC_INTERNAL_H

#include "../../include/apac.h"

/* ---------------------------------------------------------------------------------------------- */
/*                              REQUIRED C STANDARD LIBRARY HEADERS                               */
/* ---------------------------------------------------------------------------------------------- */

#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <memory.h>
#include <inttypes.h>
#include <stdint.h>
#include <errno.h>

/* ---------------------------------------------------------------------------------------------- */
/*                                  PLATFORM SPECIFIC HEADERS                                     */
/* ---------------------------------------------------------------------------------------------- */

#if defined(_WIN32)

    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif

    #include <Windows.h>

    #define APAC_USE_WIN32_THREADS    1

#elif defined(__linux__) || (defined(__APPLE__) && defined(__MACH__))

    #include <unistd.h>
    #include <time.h>
    #include <sched.h>
    #include <pthread.h>

    #define APAC_USE_PTHREADS         1

#else

    #error "Unsupported operating system."

#endif


/* ---------------------------------------------------------------------------------------------- */
/*                                  COMPILER SPECIFIC HEADERS                                     */
/* ---------------------------------------------------------------------------------------------- */

#if defined(APAC_COMPILER_MSVC) || defined(APAC_COMPILER_CLANG_CL)

    #include <intrin.h>

    #define APAC_THRD_LOCAL    __declspec(thread)

#elif defined(APAC_COMPILER_GCC) || defined(APAC_COMPILER_CLANG)

    #define APAC_THRD_LOCAL    __thread

#endif


/* ---------------------------------------------------------------------------------------------- */
/*                                ARCHITECTURE SPECIFIC HEADERS                                    */
/* ---------------------------------------------------------------------------------------------- */

#if defined(APAC_ARCH_X64)

    #include <immintrin.h>

    #if defined(APAC_COMPILER_GCC) || defined(APAC_COMPILER_CLANG)
        #include <cpuid.h>
    #endif

#elif defined(APAC_ARCH_ARM64)

    #include <arm_neon.h>

#endif


/* ---------------------------------------------------------------------------------------------- */
/*                                       MACRO DEFINITIONS                                        */
/* ---------------------------------------------------------------------------------------------- */

#if defined(APAC_ARCH_X64) || defined(APAC_ARCH_ARM64)

    #define APAC_64BIT_PLATFORM     1

    #define PRI_APN_SIZE            "llu"

    #define APN_SIZE_MAX           (1ULL << 42)
    #define APN_DIG_MAX            ULLONG_MAX

    #define APN_DIG_BITS           64U
    #define APN_DIG_HIGH_BIT       (1ULL << 63)

#endif

#define APAC_PRAGMA(x)    _Pragma(#x)

#if defined(APAC_COMPILER_CLANG) || defined(APAC_COMPILER_CLANG_CL)

    #define APAC_UNROLL(x)    APAC_PRAGMA(clang loop unroll_count(x))

#elif defined(APAC_COMPILER_GCC)

    #define APAC_UNROLL(x)    APAC_PRAGMA(GCC unroll x)

#elif defined(APAC_COMPILER_MSVC)

    #define APAC_UNROLL(x)

#else

    #error "Unsupported compiler."

#endif

/* ---------------------------------------------------------------------------------------------- */
/*                                  ALWAYS ENABLED ASSERT-&-ABORT                                 */
/* ---------------------------------------------------------------------------------------------- */

#define APAC_ALWAYS_ASSERT(expr)                        \
        do                                              \
        {                                               \
            if (!(expr))                                \
            {                                           \
                fprintf(                                \
                    stderr,                             \
                    "\n\nAPAC ASSERTION FAILED! \n"     \
                    "ASSERTION: %s              \n"     \
                    "FILE: %s\nLINE: %d         \n"     \
                    "ABORTING ...             \n\n",    \
                    #expr, __FILE__, __LINE__           \
                );                                      \
                abort();                                \
            }                                           \
        } while (0)

/* ---------------------------------------------------------------------------------------------- */
/*                                 DEBUG-BUILD ONLY ASSERT-&-ABORT                                */
/* ---------------------------------------------------------------------------------------------- */

#if !defined(APAC_DISABLE_ASSERT)
    #define APAC_ASSERT(expr)   APAC_ALWAYS_ASSERT(expr)
#else
    #define APAC_ASSERT(expr)   do { /* nothing */ } while (0)
#endif

/* ---------------------------------------------------------------------------------------------- */
/*                                 DEBUG-BUILD ONLY OVERLAP CHECKS                                */
/* ---------------------------------------------------------------------------------------------- */

#if !defined(APAC_DISABLE_ASSERT)

    /* These checks are only useful on platforms with a flat address space per process. */

    #if defined(APAC_ARCH_X64) || defined(APAC_ARCH_ARM64)

        #define APAC_NO_OVERLAP(op1, size1, op2, size2)                             \
                APAC_ALWAYS_ASSERT(                                                 \
                    ((uintptr_t)(op1) + (size1)) <= (uintptr_t)(op2) ||             \
                    ((uintptr_t)(op2) + (size2)) <= (uintptr_t)(op1)                \
                )

        #define APAC_PARTIAL_OVERLAP_ABOVE(op1, size1, op2, size2)                  \
                APAC_ALWAYS_ASSERT(                                                 \
                    ((uintptr_t)(op1) + (size1)) <= ((uintptr_t)(op2) + (size2)) || \
                    ((uintptr_t)(op2) + (size2)) <= (uintptr_t)(op1)                \
                )

        #define APAC_PARTIAL_OVERLAP_BELOW(op1, size1, op2, size2)                  \
                APAC_ALWAYS_ASSERT(                                                 \
                    ((uintptr_t)(op2) + (size2)) <= ((uintptr_t)(op1) + (size1)) || \
                    ((uintptr_t)(op1) + (size1)) <= (uintptr_t)(op2)                \
                )
    #endif

#else

    #define APAC_NO_OVERLAP(op1, size1, op2, size2)             do { /* nothing */ } while (0)
    #define APAC_PARTIAL_OVERLAP_ABOVE(op1, size1, op2, size2)  do { /* nothing */ } while (0)
    #define APAC_PARTIAL_OVERLAP_BELOW(op1, size1, op2, size2)  do { /* nothing */ } while (0)

#endif

#define APAC_WARN(msg)                  \
    do                                  \
    {                                   \
        fprintf(stderr, "%s\n", msg);   \
        fflush(stderr);                 \
    } while (0)

/* ---------------------------------------------------------------------------------------------- */
/*                                      GLOBAL MEMORY ALLOCATOR                                   */
/* ---------------------------------------------------------------------------------------------- */

typedef struct apac_alloc_t
{
    apac_malloc_t custom_malloc;
    apac_realloc_t custom_realloc;
    apac_free_t custom_free;
    void* ctx;

} apac_alloc_t;

extern apac_alloc_t apac_allocator;

/* ---------------------------------------------------------------------------------------------- */
/*                                   RUNTIME CPU DISPATCH STRUCT                                  */
/* ---------------------------------------------------------------------------------------------- */

typedef struct apac_cpu_params
{
    apn_size_t karatsuba_mul_threshold;
    apn_size_t karatsuba_sqr_threshold;
    apn_size_t dnc_div_threshold;

} apac_cpu_params;

APAC_API extern apac_cpu_params curr_cpu;

/* ---------------------------------------------------------------------------------------------- */
/*                                  ALGORITHM SWITCHING THRESHOLDS                                */
/* ---------------------------------------------------------------------------------------------- */

#define KARATSUBA_MUL_THRESHOLD (curr_cpu.karatsuba_mul_threshold)
#define KARATSUBA_SQR_THRESHOLD	(curr_cpu.karatsuba_sqr_threshold)
#define DNC_DIV_THRESHOLD	    (curr_cpu.dnc_div_threshold)

/* ---------------------------------------------------------------------------------------------- */
/*                           FUNCTION-POINTERS FOR APN FUNCTION DISPATCH                          */
/* ---------------------------------------------------------------------------------------------- */

extern apn_dig_t (*apn_add_n_ptr)(
    apn_dig_t*,
    const apn_dig_t*,
    const apn_dig_t*,
    apn_size_t
);

extern apn_dig_t (*apn_sub_n_ptr)(
    apn_dig_t*,
    const apn_dig_t*,
    const apn_dig_t*,
    apn_size_t
);

extern apn_dig_t (*apn_add_one_ptr)(
    apn_dig_t*,
    const apn_dig_t*,
    apn_size_t,
    apn_dig_t
);

extern apn_dig_t (*apn_sub_one_ptr)(
    apn_dig_t*,
    const apn_dig_t*,
    apn_size_t,
    apn_dig_t
);

extern void (*apn_neg_ptr)(
    apn_dig_t*,
    const apn_dig_t*,
    apn_size_t
);

extern void (*apn_mul_one_ptr)(
    apn_dig_t*,
    const apn_dig_t*,
    apn_size_t,
    apn_dig_t
);

extern apn_dig_t (*apn_addmul_one_ptr)(
    apn_dig_t*,
    const apn_dig_t*,
    apn_size_t,
    apn_dig_t
);

extern apn_dig_t (*apn_submul_one_ptr)(
    apn_dig_t*,
    const apn_dig_t*,
    apn_size_t,
    apn_dig_t
);

extern apn_dig_t (*apn_lshift_ptr)(
    apn_dig_t*,
    const apn_dig_t*,
    apn_size_t,
    apn_dig_t
);

extern apn_dig_t(*apn_rshift_ptr)(
    apn_dig_t*,
    const apn_dig_t*,
    apn_size_t,
    apn_dig_t
);

extern void (*apn_mul_bc_ptr)(
    apn_dig_t*,
    const apn_dig_t*,
    const apn_dig_t*,
    apn_size_t,
    apn_size_t
);

extern void (*apn_sqr_bc_ptr)(
    apn_dig_t*,
    const apn_dig_t*,
    apn_size_t
);

extern void (*apn_cpy_ptr)(
    apn_dig_t*,
    const apn_dig_t*,
    apn_size_t
);

extern void (*apn_set_ptr)(
    apn_dig_t*,
    apn_size_t,
    apn_dig_t
);

extern int (*apn_cmp_ptr)(
    const apn_dig_t*,
    const apn_dig_t*,
    apn_size_t
);

extern int (*apn_is_zero_ptr)(
    const apn_dig_t*,
    apn_size_t
);

/*
    Count leading zero bits in a 64-bit word.
    Returns 64 if value is zero.
*/
static inline void CLZ(
    apn_dig_t value,
    apn_dig_t* count
)
{
#if defined(APAC_COMPILER_MSVC) || defined(APAC_COMPILER_CLANG_CL)

    unsigned long idx;
    *count = _BitScanReverse64(&idx, value) ? (apn_dig_t)(63 - idx) : 64;

#elif defined(APAC_COMPILER_GCC) || defined(APAC_COMPILER_CLANG)

    *count = value ? (apn_dig_t)__builtin_clzll(value) : 64;

#endif
}

/*
    Count trailing zero bits in a 64-bit word.
    Returns 64 if value is zero.
*/
static inline void CTZ(
    apn_dig_t value,
    apn_dig_t* count
)
{
#if defined(APAC_COMPILER_MSVC) || defined(APAC_COMPILER_CLANG_CL)

    unsigned long idx;
    *count = _BitScanForward64(&idx, value) ? (apn_dig_t)idx : 64;

#elif defined(APAC_COMPILER_GCC) || defined(APAC_COMPILER_CLANG)

    *count = value ? (apn_dig_t)__builtin_ctzll(value) : 64;

#endif
}

/*
    Rotate a 64-bit word left by count bits in place.
    The rotation count is reduced modulo 64.
*/
static inline void ROTL(
    apn_dig_t* value,
    int count
)
{
#if defined(APAC_COMPILER_MSVC) || defined(APAC_COMPILER_CLANG_CL)

    *value = _rotl64(*value, count);

#elif defined(APAC_COMPILER_GCC) || defined(APAC_COMPILER_CLANG)

    unsigned int shift = (unsigned int)count & 63U;
    *value = (*value << shift) | (*value >> ((64U - shift) & 63U));

#endif
}

/*
    Unsigned addition with carry.

    result = (op1 + op2 + c_in) mod 2^64

    c_in  : Carry-in bit (0 or 1).
    c_out : Carry-out bit (0 or 1).
*/
static inline void ADC(
    apn_dig_t c_in,
    apn_dig_t op1,
    apn_dig_t op2,
    apn_dig_t* result,
    apn_dig_t* c_out
)
{
#if (defined(APAC_COMPILER_MSVC) || defined(APAC_COMPILER_CLANG_CL)) && \
     defined(APAC_ARCH_X64)

    *c_out = _addcarry_u64((unsigned char)c_in, op1, op2, result);

#elif defined(APAC_COMPILER_CLANG) || defined(APAC_COMPILER_CLANG_CL) || \
      (defined(APAC_COMPILER_GCC) && (__GNUC__ >= 14))

    unsigned long long carry;

    *result = __builtin_addcll(op1, op2, c_in, &carry);
    *c_out  = (apn_dig_t)carry;

#else

    apn_dig_t sum = op1 + op2;
    apn_dig_t c1  = op1 > sum;

    apn_dig_t res = sum + c_in;
    apn_dig_t c2  = sum > res;

    *result = res;
    *c_out  = c1 | c2;

#endif
}

/*
    Unsigned subtraction with borrow.

    result = (op1 - op2 - b_in) mod 2^64

    b_in  : Borrow-in bit (0 or 1).
    b_out : Borrow-out bit (0 or 1).
*/
static inline void SBB(
    apn_dig_t b_in,
    apn_dig_t op1,
    apn_dig_t op2,
    apn_dig_t* result,
    apn_dig_t* b_out
)
{
#if (defined(APAC_COMPILER_MSVC) || defined(APAC_COMPILER_CLANG_CL)) && \
     defined(APAC_ARCH_X64)

    *b_out = _subborrow_u64((unsigned char)b_in, op1, op2, result);

#elif defined(APAC_COMPILER_CLANG) || \
      defined(APAC_COMPILER_CLANG_CL) || \
      (defined(APAC_COMPILER_GCC) && (__GNUC__ >= 14))

    unsigned long long borrow;

    *result = __builtin_subcll(op1, op2, b_in, &borrow);
    *b_out  = (apn_dig_t)borrow;

#else

    apn_dig_t diff = op1 - op2;
    apn_dig_t b1   = op1 < op2;

    apn_dig_t res  = diff - b_in;
    apn_dig_t b2   = diff < b_in;

    *result = res;
    *b_out  = b1 | b2;

#endif
}

/*
    Unsigned 64-bit by 64-bit multiplication.

    product = op1 * op2

    low  : Lower 64 bits of the 128-bit product.
    high : Upper 64 bits of the 128-bit product.
*/
static inline void MUL(
    apn_dig_t op1,
    apn_dig_t op2,
    apn_dig_t* low,
    apn_dig_t* high
)
{
#if defined(APAC_COMPILER_MSVC) || defined(APAC_COMPILER_CLANG_CL)

    #if defined(APAC_ARCH_X64)

        *low = _umul128(op1, op2, high);

    #elif defined(APAC_ARCH_ARM64)

        *low  = op1 * op2;
        *high = __umulh(op1, op2);

    #endif

#elif defined(APAC_COMPILER_GCC) || defined(APAC_COMPILER_CLANG)

    __uint128_t product = (__uint128_t)op1 * op2;

    *low  = (apn_dig_t)product;
    *high = (apn_dig_t)(product >> 64);

#endif
}

#endif