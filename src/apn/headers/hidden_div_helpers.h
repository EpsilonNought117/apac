#ifndef HIDDEN_DIV_HELPERS_H
#define HIDDEN_DIV_HELPERS_H

#include "../../header/apac_internal.h"

/**
 * Algorithm 2: RECIPROCAL_WORD
 *
 * Compute the exact single-word reciprocal of a normalized
 * single-word divisor using Newton-Raphson iterations.
 *
 * Word base:
 *   beta = 2^64
 *
 * Preconditions:
 *   beta / 2 <= d < beta
 *
 * Reciprocal:
 *   v = floor((beta^2 - 1) / d) - beta
 *
 * Algorithm correspondence:
 *   Line  1 : Extract the least significant bit of d.
 *   Line  2 : Extract the upper 9 bits of d.
 *   Line  3 : Construct the rounded-up 40-bit approximation.
 *   Line  4 : Construct the ceiling of d / 2.
 *   Line  5 : Obtain the initial reciprocal from the lookup table.
 *   Line  6 : Perform the first Newton-Raphson refinement.
 *   Line  7 : Perform the second Newton-Raphson refinement.
 *   Line  8 : Compute the residual for the final refinement.
 *   Line  9 : Construct the full-word reciprocal approximation.
 *   Line 10 : Apply the final exactness correction.
 *   Line 11 : Return the reciprocal.
 *
 * Implementation notes:
 *   - The initial reciprocal approximation uses a 256-entry LUT.
 *   - The implicit leading bit of v3 and v4 is not stored.
 *   - The term 2^96 in line 8 vanishes under word-size modular arithmetic.
 *   - Arithmetic modulo beta is implicit through unsigned wraparound.
 *
 * Reference:
 *   Niels Moeller, Torbjorn Granlund
 *   "Improved Division by Invariant Integers"
 *   Algorithm 2, page 3.
 *
 *   https://gmplib.org/~tege/division-paper.pdf
 */
static apn_dig_t apn_recip_word_2by1(
    apn_dig_t d
)
{
    /* Preconditions from the paper. */
    APAC_ASSERT(d & APN_DIG_HIGH_BIT);

    /* Line 5: LUT for floor((2^19 - 3 * 2^8) / d9). */
    static const uint16_t D9_LUT[256] =
    {
        2045, 2037, 2029, 2021, 2013, 2005, 1998, 1990,
        1983, 1975, 1968, 1960, 1953, 1946, 1938, 1931,
        1924, 1917, 1910, 1903, 1896, 1889, 1883, 1876,
        1869, 1863, 1856, 1849, 1843, 1836, 1830, 1824,
        1817, 1811, 1805, 1799, 1792, 1786, 1780, 1774,
        1768, 1762, 1756, 1750, 1745, 1739, 1733, 1727,
        1722, 1716, 1710, 1705, 1699, 1694, 1688, 1683,
        1677, 1672, 1667, 1661, 1656, 1651, 1646, 1641,
        1636, 1630, 1625, 1620, 1615, 1610, 1605, 1600,
        1596, 1591, 1586, 1581, 1576, 1572, 1567, 1562,
        1558, 1553, 1548, 1544, 1539, 1535, 1530, 1526,
        1521, 1517, 1513, 1508, 1504, 1500, 1495, 1491,
        1487, 1483, 1478, 1474, 1470, 1466, 1462, 1458,
        1454, 1450, 1446, 1442, 1438, 1434, 1430, 1426,
        1422, 1418, 1414, 1411, 1407, 1403, 1399, 1396,
        1392, 1388, 1384, 1381, 1377, 1374, 1370, 1366,
        1363, 1359, 1356, 1352, 1349, 1345, 1342, 1338,
        1335, 1332, 1328, 1325, 1322, 1318, 1315, 1312,
        1308, 1305, 1302, 1299, 1295, 1292, 1289, 1286,
        1283, 1280, 1276, 1273, 1270, 1267, 1264, 1261,
        1258, 1255, 1252, 1249, 1246, 1243, 1240, 1237,
        1234, 1231, 1228, 1226, 1223, 1220, 1217, 1214,
        1211, 1209, 1206, 1203, 1200, 1197, 1195, 1192,
        1189, 1187, 1184, 1181, 1179, 1176, 1173, 1171,
        1168, 1165, 1163, 1160, 1158, 1155, 1153, 1150,
        1148, 1145, 1143, 1140, 1138, 1135, 1133, 1130,
        1128, 1125, 1123, 1121, 1118, 1116, 1113, 1111,
        1109, 1106, 1104, 1102, 1099, 1097, 1095, 1092,
        1090, 1088, 1086, 1083, 1081, 1079, 1077, 1074,
        1072, 1070, 1068, 1066, 1064, 1061, 1059, 1057,
        1055, 1053, 1051, 1049, 1047, 1044, 1042, 1040,
        1038, 1036, 1034, 1032, 1030, 1028, 1026, 1024
    };

    /* Lines 1-4: Construct the required divisor approximations. */
    apn_dig_t d0  = d & 1;           /* Line 1 */
    apn_dig_t d9  = d >> 55;         /* Line 2 */
    apn_dig_t d40 = (d >> 24) + 1;   /* Line 3 */
    apn_dig_t d63 = (d >> 1) + d0;   /* Line 4 */

    /* Line 5: Obtain the initial reciprocal approximation. */
    apn_dig_t v0 = (apn_dig_t)D9_LUT[d9 - 256];

    /* Line 6: First Newton-Raphson refinement. */
    apn_dig_t v1 = (v0 << 11) - ((v0 * v0 * d40) >> 40) - 1;

    /* Line 7: Second Newton-Raphson refinement. */
    apn_dig_t v2 = (v1 << 13) + ((v1 * ((1ULL << 60) - v1 * d40)) >> 47);

    /* Line 8: Compute the residual for the final refinement. */
    apn_dig_t e = (v2 >> 1) * d0 - v2 * d63;

    /* Line 9: Construct the full-word reciprocal approximation. */
    apn_dig_t h1 = 0, l1 = 0;
    MUL(e, v2, &l1, &h1);
    apn_dig_t v3 = (h1 >> 1) + (v2 << 31);

    /* Line 10: Apply the final reciprocal correction. */
    apn_dig_t l2 = 0, h2 = 0;
    MUL(v3, d, &l2, &h2);

    apn_dig_t c  = (l2 + d) < l2;
    apn_dig_t v4 = v3 - (h2 + d + c);

    /* Line 11: Return the exact reciprocal. */
    return v4;
}

/**
 * Algorithm 6: RECIPROCAL_WORD_3BY2
 *
 * Compute the exact single-word reciprocal of a normalized
 * two-word divisor by adjusting the reciprocal of its upper word.
 *
 * Word base:
 *   beta = 2^64
 *
 * Preconditions:
 *   beta / 2 <= d1 < beta
 *   0 <= d0 < beta
 *
 * Reciprocal:
 *   v = floor((beta^3 - 1) / <d1, d0>) - beta
 *
 * Algorithm correspondence:
 *   Line  1     : Compute the initial reciprocal using d1.
 *   Line  2     : Compute the lower word of v * d1.
 *   Line  3     : Incorporate the lower divisor word d0.
 *   Lines 4-9   : Apply the first reciprocal correction.
 *   Line  10    : Compute the full product v * d0.
 *   Line  11    : Incorporate the upper word of that product.
 *   Lines 12-15 : Apply the second reciprocal correction.
 *   Line  16    : Return the reciprocal.
 *
 * Implementation notes:
 *   - The initial reciprocal is computed by Algorithm 2.
 *   - Both correction stages are expressed using conditional arithmetic.
 *   - Carry-out is detected by comparing the wrapped sum against
 *     one of its original operands.
 *   - Arithmetic modulo beta is implicit through unsigned wraparound.
 *
 * Reference:
 *   Niels Moeller, Torbjorn Granlund
 *   "Improved Division by Invariant Integers"
 *   Algorithm 6, page 6.
 *
 *   https://gmplib.org/~tege/division-paper.pdf
 */
static apn_dig_t apn_recip_word_3by2(
    apn_dig_t d1,
    apn_dig_t d0
)
{
    /* Line 1: Compute the reciprocal of the upper divisor word. */
    apn_dig_t v = apn_recip_word_2by1(d1);

    /* Line 2: Compute the lower word of v * d1. */
    apn_dig_t p = v * d1;

    /* Line 3: Incorporate the lower divisor word. */
    p += d0;

    /* Lines 4-9: First reciprocal correction. */
    {
        apn_dig_t c1 = (p < d0);
        apn_dig_t c2 = c1 & (p >= d1);

        v -= c1 + c2;
        p -= d1 * (c1 + c2);
    }

    /* Line 10: Compute the full product <t1, t0> = v * d0. */
    apn_dig_t t0 = 0, t1 = 0;
    MUL(v, d0, &t0, &t1);

    /* Line 11: Incorporate the upper word of the product. */
    p += t1;

    /* Lines 12-15: Second reciprocal correction. */
    {
        apn_dig_t c1 = (p < t1);
        apn_dig_t c2 = c1 & ((p > d1) | ((p == d1) & (t0 >= d0)));

        v -= c1 + c2;
    }

    /* Line 16: Return the exact reciprocal. */
    return v;
}

/**
 * Algorithm 4: DIV2BY1
 *
 * Divide a two-word numerator by a normalized single-word
 * divisor using a precomputed single-word reciprocal.
 *
 * Word base:
 *   beta = 2^64
 *
 * Preconditions:
 *   beta / 2 <= d < beta
 *   0 <= u1 < d
 *   0 <= u0 < beta
 *
 * Reciprocal:
 *   v = floor((beta^2 - 1) / d) - beta
 *
 * Result:
 *   q = floor(<u1, u0> / d)
 *   r = <u1, u0> - q * d
 *
 * Algorithm correspondence:
 *   Line  1    : Compute the full product v * u1.
 *   Line  2    : Add the two-word numerator to the product.
 *   Line  3    : Increment the quotient candidate.
 *   Line  4    : Compute the candidate remainder modulo beta.
 *   Lines 5-7  : Apply the first quotient and remainder correction.
 *   Lines 8-10 : Apply the second quotient and remainder correction.
 *   Line  11   : Return the exact quotient and remainder.
 *
 * Implementation notes:
 *   - The reciprocal is precomputed by Algorithm 2.
 *   - Both correction stages are expressed using conditional arithmetic.
 *   - Arithmetic modulo beta is implicit through unsigned wraparound.
 *   - The quotient is returned directly and the remainder is written
 *     through the output pointer r.
 *
 * Reference:
 *   Niels Moeller, Torbjorn Granlund
 *   "Improved Division by Invariant Integers"
 *   Algorithm 4, page 4.
 *
 *   https://gmplib.org/~tege/division-paper.pdf
 */
static inline apn_dig_t apn_udiv_2by1(
    apn_dig_t u1,
    apn_dig_t u0,
    apn_dig_t d,
    apn_dig_t v,
    apn_dig_t* r
)
{
    /* Preconditions from the paper. */
    APAC_ASSERT(u1 < d);
    APAC_ASSERT(d & APN_DIG_HIGH_BIT);

    /* Line 1: Compute the full product <q1, q0> = v * u1. */
    apn_dig_t q0 = 0, q1 = 0;
    MUL(v, u1, &q0, &q1);

    /* Line 2: Add the two-word numerator to the product. */
    apn_dig_t c = 0;
    ADC(0ULL, q0, u0, &q0, &c);
    ADC(c, q1, u1, &q1, &c);

    /* Line 3: Increment the quotient candidate. */
    q1++;

    /* Line 4: Compute the candidate remainder modulo beta. */
    apn_dig_t rem = u0 - q1 * d;

    /* Lines 5-7: First quotient and remainder correction. */
    {
        apn_dig_t m = (rem > q0);

        q1  -= m;
        rem += m ? d : 0;
    }

    /* Lines 8-10: Second quotient and remainder correction. */
    {
        apn_dig_t m = (rem >= d);

        q1  += m;
        rem -= m ? d : 0;
    }

    /* Line 11: Return the exact quotient and remainder. */
    *r = rem;
    return q1;
}

/**
 * Algorithm: DIVAPPR2
 *
 * Compute an approximate single-word quotient for schoolbook
 * multiword division using a precomputed reciprocal of a
 * normalized two-word divisor.
 *
 * Word base:
 *   beta = 2^64
 *
 * Preconditions:
 *   beta / 2 <= d1 < beta
 *   <u1, u0> <= <d1, d0>
 *
 * Reciprocal:
 *   v = floor((beta^3 - 1) / <d1, d0>) - beta
 *
 * Result:
 *   q approximately equals <u1, u0, 0> / <d1, d0>
 *
 * Algorithm correspondence:
 *   Line  1     : Precomputed reciprocal supplied by the caller.
 *   Lines 2-3   : Detect saturation at beta - 1.
 *   Line  4     : Compute the initial two-word quotient estimate.
 *   Line  5     : Construct the initial quotient candidate.
 *   Line  6     : Compute the upper word of q * d0.
 *   Line  7     : Compute the approximate remainder modulo beta.
 *   Lines 8-10  : Apply the first quotient and remainder adjustment.
 *   Lines 11-12 : Apply the second quotient adjustment.
 *   Line  13    : Return the approximate quotient.
 *
 * Implementation notes:
 *   - The reciprocal is precomputed by RECIPROCAL_WORD_3BY2.
 *   - The saturation condition is evaluated upfront, but the
 *     saturated quotient is selected at the end.
 *   - Both adjustment stages are expressed using conditional arithmetic.
 *   - Arithmetic modulo beta is implicit through unsigned wraparound.
 *   - Line 5 uses q = q1 + 1, as required by the correctness
 *     proof, correcting an apparent typo in the pseudocode.
 *   - The returned quotient is approximate and may require a
 *     subsequent correction during schoolbook division.
 *
 * Reference:
 *   Niels Moller
 *   "Quotient approximation for schoolbook division"
 *   August 21, 2026
 *   Section 4, page 4, Algorithm DIVAPPR2.
 *
 *   https://www.lysator.liu.se/~nisse/misc/schoolbook-divappr.pdf
 */
static inline apn_dig_t apn_udiv_2by2_appr(
    apn_dig_t u1,
    apn_dig_t u0,
    apn_dig_t d1,
    apn_dig_t d0,
    apn_dig_t v
)
{
    /* Preconditions from the paper. */
    APAC_ASSERT(d1 & APN_DIG_HIGH_BIT);
    APAC_ASSERT((u1 < d1) || (u1 == d1 && u0 <= d0));

    /* Lines 2-3: Check for a saturated quotient estimate. */
    apn_dig_t lo = d0 - d1;
    apn_dig_t b  = (d0 < d1);
    apn_dig_t hi = d1 - b;

    apn_dig_t saturated = (u1 > hi) | ((u1 == hi) && (u0 >= lo));

    /* Line 4: Compute <q1, q0> = v * u1 + <u1, u0>. */
    apn_dig_t q0 = 0, q1 = 0;
    apn_dig_t c = 0;

    MUL(v, u1, &q0, &q1);
    ADC(0ULL, q0, u0, &q0, &c);
    ADC(c, q1, u1, &q1, &c);

    /* Line 5: Construct the initial quotient candidate. */
    apn_dig_t q = q1 + 1;

    /* Line 6: Compute the upper word of q * d0. */
    apn_dig_t p0 = 0, p1 = 0;
    MUL(q, d0, &p0, &p1);

    /* Line 7: Compute the approximate remainder modulo beta. */
    apn_dig_t r = u0 - q * d1 - p1 - 1;

    /* Lines 8-10: First quotient and remainder adjustment. */
    apn_dig_t c1 = (r >= q0);

    q -= c1;
    r += c1 ? (d1 + 1) : 0U;

    /* Lines 11-12: Second quotient adjustment. */
    apn_dig_t c2 = (r >= (d1 - 1));

    q += c2;

    /* Lines 3 and 13: Select the saturated or computed quotient. */
    return saturated ? APN_DIG_MAX : q;
}

#endif