#include "../headers/hidden_div_helpers.h"
#include "../headers/hidden_div.h"

apn_dig_t apn_basecase_div(
    apn_dig_t* quotient,
    apn_dig_t* dividend,
    const apn_dig_t* divisor,
    apn_size_t size_divd,
    apn_size_t size_dvsr
)
{
    APAC_ASSERT(size_dvsr >= 2);
    APAC_ASSERT(size_divd > size_dvsr);
    APAC_ASSERT((divisor[size_dvsr - 1] & (APN_DIG_HIGH_BIT)));
    
    apn_size_t m = size_divd - size_dvsr;
    apn_size_t n = size_dvsr;
    apn_dig_t q_msd = 0ULL;

    int cmp_res = apn_cmp(dividend + m, divisor, n);
    
    if (cmp_res != -1)  // dividend >= (divisor * B ^ m) where B is (2 ^ (APN_DIG_BITS))
    {
        apn_sub_n(dividend + m, dividend + m, divisor, n);
        q_msd = 1ULL;
    }

    apn_dig_t d1 = divisor[n - 1];
    apn_dig_t d0 = divisor[n - 2];
    apn_dig_t v = apn_recip_word_3by2(d1, d0);

    for (apn_size_t j = m - 1; j < m; j--)
    {
        apn_dig_t u1 = dividend[n + j];
        apn_dig_t u0 = dividend[n + j - 1];

        apn_dig_t qhat = apn_udiv_2by2_appr(u1, u0, d1, d0, v);

        apn_dig_t borrow_out = apn_submul_one(dividend + j, divisor, n, qhat);

        if (borrow_out)
        {
            qhat--;
            borrow_out -= apn_add(dividend + j, dividend + j, divisor, size_divd - j, n);
        }
    
        quotient[j] = qhat;
    }

    return q_msd;
}
