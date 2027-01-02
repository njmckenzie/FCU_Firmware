/* Host check of the climate EEPROM image. No board and no flash. */

#include <stdio.h>
#include <string.h>
#include "climate_blob.h"
#include "gap_blob.h"

static int g_fail;

static void expect_eq(const char *name, unsigned int got, unsigned int want)
{
    if (got != want) {
        printf("FAIL %s: got %u want %u\n", name, got, want);
        g_fail = 1;
    }
}

static void defaults(climate_saved_t *v)
{
    v->kp_x100 = 1000u;
    v->ti_s = 5u;
    v->td_s = 0u;
    v->pid_interval_s = 10u;
    v->close_delay_s = 300u;
    v->min_on_s = 300u;
    v->min_off_s = 300u;
    v->humid_band = 3u;
    v->dehum_floor_f = 68u;
    v->gain_ref_f = 0u;
    v->coil_on_f = 10u;
    v->coil_off_f = 5u;
    v->dew_margin_tf = 20u;
    v->fan_min_run_s = 120u;
    v->dht_pin = 1u;
}

static void expect_same(const char *tag, const climate_saved_t *got,
                        const climate_saved_t *want)
{
    char name[64];

    sprintf(name, "%s kp", tag);
    expect_eq(name, got->kp_x100, want->kp_x100);
    sprintf(name, "%s ti", tag);
    expect_eq(name, got->ti_s, want->ti_s);
    sprintf(name, "%s td", tag);
    expect_eq(name, got->td_s, want->td_s);
    sprintf(name, "%s interval", tag);
    expect_eq(name, got->pid_interval_s, want->pid_interval_s);
    sprintf(name, "%s delay", tag);
    expect_eq(name, got->close_delay_s, want->close_delay_s);
    sprintf(name, "%s min on", tag);
    expect_eq(name, got->min_on_s, want->min_on_s);
    sprintf(name, "%s min off", tag);
    expect_eq(name, got->min_off_s, want->min_off_s);
    sprintf(name, "%s humid", tag);
    expect_eq(name, got->humid_band, want->humid_band);
    sprintf(name, "%s floor", tag);
    expect_eq(name, got->dehum_floor_f, want->dehum_floor_f);
    sprintf(name, "%s gain", tag);
    expect_eq(name, got->gain_ref_f, want->gain_ref_f);
    sprintf(name, "%s coil on", tag);
    expect_eq(name, got->coil_on_f, want->coil_on_f);
    sprintf(name, "%s coil off", tag);
    expect_eq(name, got->coil_off_f, want->coil_off_f);
    sprintf(name, "%s dew", tag);
    expect_eq(name, got->dew_margin_tf, want->dew_margin_tf);
    sprintf(name, "%s fan run", tag);
    expect_eq(name, got->fan_min_run_s, want->fan_min_run_s);
    sprintf(name, "%s dht pin", tag);
    expect_eq(name, got->dht_pin, want->dht_pin);
}

int main(void)
{
    unsigned char blob[CLIMATE_LEN];
    unsigned char ee[256];
    climate_saved_t ram;
    climate_saved_t want;
    unsigned int i;

    /* Defaults used when no saved blob is present. */
    defaults(&ram);
    climate_blob_pack(blob, &ram);
    memset(&ram, 0, sizeof(ram));
    if (climate_blob_unpack(blob, &ram) == 0u) {
        printf("FAIL defaults unpack\n");
        return 1;
    }
    defaults(&want);
    expect_same("default", &ram, &want);
    expect_eq("never-changed min on", ram.min_on_s, 300u);
    expect_eq("never-changed min off", ram.min_off_s, 300u);

    /* A write survives a simulated power cycle: pack, store, clear RAM, load. */
    defaults(&want);
    want.kp_x100 = 800u;
    want.ti_s = 8u;
    want.td_s = 1u;
    want.pid_interval_s = 12u;
    want.close_delay_s = 90u;
    want.min_on_s = 45u;
    want.min_off_s = 60u;
    want.humid_band = 4u;
    want.dehum_floor_f = 70u;
    want.gain_ref_f = 6u;
    want.coil_on_f = 12u;
    want.coil_off_f = 6u;
    want.dew_margin_tf = 15u;
    want.fan_min_run_s = 90u;
    want.dht_pin = 0u;
    climate_blob_pack(blob, &want);
    for (i = 0u; i < CLIMATE_LEN; i++) {
        ee[CLIMATE_EE_ADDR + i] = blob[i];
    }
    defaults(&ram);
    for (i = 0u; i < CLIMATE_LEN; i++) {
        blob[i] = ee[CLIMATE_EE_ADDR + i];
    }
    if (climate_blob_unpack(blob, &ram) == 0u) {
        printf("FAIL saved unpack\n");
        return 1;
    }
    expect_same("saved", &ram, &want);

    /* Blank EEPROM and a bad checksum leave the caller's values alone. */
    for (i = 0u; i < CLIMATE_LEN; i++) {
        blob[i] = 0xFFu;
    }
    defaults(&ram);
    if (climate_blob_unpack(blob, &ram) != 0u) {
        printf("FAIL blank EEPROM accepted\n");
        g_fail = 1;
    }
    defaults(&want);
    expect_same("blank stays default", &ram, &want);
    expect_eq("blank min on stays 300", ram.min_on_s, 300u);
    expect_eq("blank min off stays 300", ram.min_off_s, 300u);

    defaults(&want);
    climate_blob_pack(blob, &want);
    blob[30] = (unsigned char)(blob[30] ^ 0x01u);
    defaults(&ram);
    if (climate_blob_unpack(blob, &ram) != 0u) {
        printf("FAIL bad checksum accepted\n");
        g_fail = 1;
    }
    expect_same("bad sum stays default", &ram, &want);

    /* A saved zero for the valve timers must survive; only a never-written
       restart comes back as 300. */
    defaults(&want);
    want.min_on_s = 0u;
    want.min_off_s = 0u;
    climate_blob_pack(blob, &want);
    defaults(&ram);
    if (climate_blob_unpack(blob, &ram) == 0u) {
        printf("FAIL saved zero unpack\n");
        return 1;
    }
    expect_eq("saved zero min on", ram.min_on_s, 0u);
    expect_eq("saved zero min off", ram.min_off_s, 0u);

    /* Out-of-range fields that a write would reject are not loaded. */
    defaults(&want);
    climate_blob_pack(blob, &want);
    blob[8] = 0u;
    blob[9] = 0u;
    blob[30] = 0u;
    blob[31] = 0u;
    {
        unsigned int sum = 0u;
        for (i = 0u; i < 30u; i++) {
            sum = (unsigned int)(sum + blob[i]);
        }
        blob[30] = (unsigned char)(sum & 0xFFu);
        blob[31] = (unsigned char)(sum >> 8);
    }
    defaults(&ram);
    if (climate_blob_unpack(blob, &ram) != 0u) {
        printf("FAIL zero interval accepted\n");
        g_fail = 1;
    }
    expect_eq("zero interval stays default", ram.pid_interval_s, 10u);

    if (CLIMATE_EE_ADDR < (unsigned int)(GAP_EE_ADDR + GAP_LEN)) {
        printf("FAIL blob overlaps earlier EEPROM images\n");
        g_fail = 1;
    }
    if ((unsigned int)CLIMATE_EE_ADDR + CLIMATE_LEN > 256u) {
        printf("FAIL blob runs past the 256-byte EEPROM\n");
        g_fail = 1;
    }

    if (g_fail != 0) {
        return 1;
    }
    printf("climate blob tests passed\n");
    return 0;
}
