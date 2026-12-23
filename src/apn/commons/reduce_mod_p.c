#include "../headers/ntt_primes.h"

/*
    Reduce a 64-bit unsigned integer modulo a 50-bit prime.
*/
static inline apn_dig_t mod_p50(
    apn_dig_t x,
    apn_dig_t prime,
    apn_dig_t magic,
    apn_dig_t shift
)
{
    apn_dig_t low, high;

    MUL(x, magic, &low, &high);

    const apn_dig_t q = high >> shift;

    apn_dig_t r = x - q * prime;
    r = (r >= prime) ? r - prime : r;

    return r;
}


void apn_mod_p50_u64(
    apn_dig_t* arr2,
    const apn_dig_t* arr1,
    apn_size_t n,
    apn_dig_t prime,
    apn_dig_t magic,
    apn_dig_t shift
)
{
APAC_UNROLL(4)
    for (apn_size_t i = 0; i < n; i++)
    {
        arr2[i] = mod_p50(arr1[i], prime, magic, shift);
    }
}


void apn_mod_p50_f64(
    double* arr2,
    const apn_dig_t* arr1,
    apn_size_t n,
    apn_dig_t prime,
    apn_dig_t magic,
    apn_dig_t shift
)
{
APAC_UNROLL(4)
    for (apn_size_t i = 0; i < n; i++)
    {
        arr2[i] = (double)mod_p50(arr1[i], prime, magic, shift);
    }
}