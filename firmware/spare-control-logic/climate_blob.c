#include "climate_blob.h"

static unsigned int climate_blob_sum(const unsigned char *b)
{
    unsigned int sum;
    unsigned char i;

    sum = 0u;
    for (i = 0u; i < 30u; i++) {
        sum = (unsigned int)(sum + b[i]);
    }
    return sum;
}

static void put_u16(unsigned char *b, unsigned char off, unsigned int v)
{
    b[off] = (unsigned char)(v & 0xFFu);
    b[off + 1u] = (unsigned char)(v >> 8);
}

static unsigned int get_u16(const unsigned char *b, unsigned char off)
{
    return (unsigned int)b[off] | ((unsigned int)b[off + 1u] << 8);
}

static unsigned char climate_saved_ok(const climate_saved_t *v)
{
    if (v->pid_interval_s == 0u) {
        return 0u;
    }
    if (v->humid_band > 20u) {
        return 0u;
    }
    if (v->dehum_floor_f > 99u) {
        return 0u;
    }
    if (v->gain_ref_f > 99u) {
        return 0u;
    }
    if (v->coil_on_f > 99u) {
        return 0u;
    }
    if (v->coil_off_f > 99u) {
        return 0u;
    }
    if (v->dew_margin_tf > 100u) {
        return 0u;
    }
    if (v->dht_pin > 1u) {
        return 0u;
    }
    return 1u;
}

void climate_blob_pack(unsigned char *b, const climate_saved_t *v)
{
    unsigned char i;
    unsigned int sum;

    for (i = 0u; i < CLIMATE_LEN; i++) {
        b[i] = 0u;
    }
    b[0] = CLIMATE_MAGIC;
    b[1] = CLIMATE_VER;
    put_u16(b, 2u, v->kp_x100);
    put_u16(b, 4u, v->ti_s);
    put_u16(b, 6u, v->td_s);
    put_u16(b, 8u, v->pid_interval_s);
    put_u16(b, 10u, v->close_delay_s);
    put_u16(b, 12u, v->min_on_s);
    put_u16(b, 14u, v->min_off_s);
    b[16] = v->humid_band;
    b[17] = v->dehum_floor_f;
    b[18] = v->gain_ref_f;
    b[19] = v->coil_on_f;
    b[20] = v->coil_off_f;
    put_u16(b, 21u, v->dew_margin_tf);
    put_u16(b, 23u, v->fan_min_run_s);
    b[25] = v->dht_pin;
    sum = climate_blob_sum(b);
    b[30] = (unsigned char)(sum & 0xFFu);
    b[31] = (unsigned char)(sum >> 8);
}

static void climate_migrate_v1(climate_saved_t *v)
{
    unsigned long ti;

    if (v->kp_x100 == 1000u && v->ti_s == 5u) {
        v->kp_x100 = 2000u;
        v->ti_s = 900u;
        return;
    }
    if (v->ti_s == 0u) {
        return;
    }
    ti = (unsigned long)v->ti_s * 10ul;
    if (ti > 65535ul) {
        ti = 65535ul;
    }
    v->ti_s = (unsigned int)ti;
}

unsigned char climate_blob_unpack(const unsigned char *b, climate_saved_t *v)
{
    unsigned int sum;
    unsigned int got;
    unsigned char ver;
    climate_saved_t tmp;

    ver = b[1];
    if (b[0] != CLIMATE_MAGIC
        || (ver != CLIMATE_VER && ver != CLIMATE_VER_V1)) {
        return 0u;
    }
    sum = climate_blob_sum(b);
    got = (unsigned int)b[30] | ((unsigned int)b[31] << 8);
    if (sum != got) {
        return 0u;
    }
    tmp.kp_x100 = get_u16(b, 2u);
    tmp.ti_s = get_u16(b, 4u);
    tmp.td_s = get_u16(b, 6u);
    tmp.pid_interval_s = get_u16(b, 8u);
    tmp.close_delay_s = get_u16(b, 10u);
    tmp.min_on_s = get_u16(b, 12u);
    tmp.min_off_s = get_u16(b, 14u);
    tmp.humid_band = b[16];
    tmp.dehum_floor_f = b[17];
    tmp.gain_ref_f = b[18];
    tmp.coil_on_f = b[19];
    tmp.coil_off_f = b[20];
    tmp.dew_margin_tf = get_u16(b, 21u);
    tmp.fan_min_run_s = get_u16(b, 23u);
    tmp.dht_pin = b[25];
    if (climate_saved_ok(&tmp) == 0u) {
        return 0u;
    }
    if (ver == CLIMATE_VER_V1) {
        climate_migrate_v1(&tmp);
    }
    /* Older images may hold a valve timer above the write limit.
       Clamp those two fields. Do not reject the saved image. */
    if (tmp.min_on_s > CLIMATE_VALVE_TIMER_MAX_S) {
        tmp.min_on_s = CLIMATE_VALVE_TIMER_MAX_S;
    }
    if (tmp.min_off_s > CLIMATE_VALVE_TIMER_MAX_S) {
        tmp.min_off_s = CLIMATE_VALVE_TIMER_MAX_S;
    }
    *v = tmp;
    return 1u;
}
