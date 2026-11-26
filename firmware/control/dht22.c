/* See dht22.h */

#include "dht22.h"

/* 1000 × ln(RH/100) for RH = 0..100 %. RH 0 uses ln(0.001). */
static const int DHT_LN_RH_MILLI[101] = {
    /* 0% */
    -6908, -4605, -3912, -3507, -3219, -2996, -2813, -2659, -2526, -2408,
    /* 10% */
    -2303, -2207, -2120, -2040, -1966, -1897, -1833, -1772, -1715, -1661,
    /* 20% */
    -1609, -1561, -1514, -1470, -1427, -1386, -1347, -1309, -1273, -1238,
    /* 30% */
    -1204, -1171, -1139, -1109, -1079, -1050, -1022, -994, -968, -942,
    /* 40% */
    -916, -892, -868, -844, -821, -799, -777, -755, -734, -713,
    /* 50% */
    -693, -673, -654, -635, -616, -598, -580, -562, -545, -528,
    /* 60% */
    -511, -494, -478, -462, -446, -431, -416, -400, -386, -371,
    /* 70% */
    -357, -342, -329, -315, -301, -288, -274, -261, -248, -236,
    /* 80% */
    -223, -211, -198, -186, -174, -163, -151, -139, -128, -117,
    /* 90% */
    -105, -94, -83, -73, -62, -51, -41, -30, -20, -10,
    /* 100% */
    0
};

int dht22_c10_to_tf(int tc_x10)
{
    /* °F×10 = °C×10 × 9/5 + 320 */
    return (int)(((long)tc_x10 * 9L) / 5L + 320L);
}

int dht22_tf_to_c10(int tf)
{
    return (int)(((long)(tf - 320) * 5L) / 9L);
}

void dht22_bits_to_bytes(const unsigned char hi_is_one[40],
                         unsigned char bytes[5])
{
    unsigned char i;
    unsigned char b;
    unsigned char bit;
    unsigned char v;

    for (b = 0u; b < 5u; b++) {
        v = 0u;
        for (bit = 0u; bit < 8u; bit++) {
            i = (unsigned char)(b * 8u + bit);
            v = (unsigned char)(v << 1);
            if (hi_is_one[i] != 0u) {
                v = (unsigned char)(v | 1u);
            }
        }
        bytes[b] = v;
    }
}

unsigned char dht22_decode(const unsigned char bytes[5], dht22_sample_t *out)
{
    unsigned char sum;
    unsigned int hum;
    unsigned int raw_t;
    int tc_x10;

    sum = (unsigned char)((bytes[0] + bytes[1] + bytes[2] + bytes[3]) & 0xFFu);
    if (sum != bytes[4]) {
        return DHT22_ERR_CHECKSUM;
    }

    hum = ((unsigned int)bytes[0] << 8) | (unsigned int)bytes[1];
    raw_t = ((unsigned int)bytes[2] << 8) | (unsigned int)bytes[3];

    /* Humidity 0..999.9 % (datasheet); reject nonsense. */
    if (hum > 1000u) {
        return DHT22_ERR_RANGE;
    }

    /* Temperature: bit 15 = sign (sign-and-magnitude, not two's complement). */
    if ((raw_t & 0x8000u) != 0u) {
        tc_x10 = -(int)(raw_t & 0x7FFFu);
    } else {
        tc_x10 = (int)raw_t;
    }
    /* Practical DHT22 range about −40..80 °C. */
    if (tc_x10 < -400 || tc_x10 > 800) {
        return DHT22_ERR_RANGE;
    }

    out->humid_x10 = hum;
    out->temp_tc_x10 = tc_x10;
    out->temp_tf = dht22_c10_to_tf(tc_x10);
    return DHT22_OK;
}

int dht22_dewpoint_tf(int temp_tf, unsigned int humid_x10)
{
    int tc_x10;
    int rh;
    long a_t;
    long b_t;
    long gamma_milli;
    long numer;
    long denom;
    int td_c10;

    if (humid_x10 == 0u) {
        /* Extremely dry — return a very low dew point. */
        return temp_tf - 400;
    }
    if (humid_x10 >= 1000u) {
        return temp_tf; /* saturated */
    }

    tc_x10 = dht22_tf_to_c10(temp_tf);
    rh = (int)((humid_x10 + 5u) / 10u); /* nearest whole % */
    if (rh < 1) {
        rh = 1;
    }
    if (rh > 100) {
        rh = 100;
    }

    /* gamma = ln(RH/100) + 17.625*T/(243.04+T), T in °C.
       Milli-gamma addend: 17625 * tc_x10 / (2430 + tc_x10)
       because T = tc_x10/10 and 243.04≈2430/10. */
    a_t = (long)tc_x10;
    b_t = 2430L + a_t;
    if (b_t == 0L) {
        b_t = 1L;
    }
    gamma_milli = (long)DHT_LN_RH_MILLI[rh]
                + (17625L * a_t) / b_t;

    /* Td_c10 = 10 * 243.04 * g / (17625 - g) ≈ 2430 * g / (17625 - g) */
    numer = 2430L * gamma_milli;
    denom = 17625L - gamma_milli;
    if (denom == 0L) {
        denom = 1L;
    }
    td_c10 = (int)(numer / denom);

    return dht22_c10_to_tf(td_c10);
}
