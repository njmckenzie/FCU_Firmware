/* EEPROM image for the remaining climate holdings.
 *
 * Saved the same way as the gap blob: magic, version, and checksum.
 * Address 0x60 sits after the settings blob at 0x00, the fan-tune blob
 * at 0x40, and the gap blob at 0x58, so those older images still load.
 *
 * Holdings: 28401–28404, 28410–28419, and 28508.
 * Version 2 is written by this firmware. Version 1 is accepted and
 * migrated: Kp 1000 with Ti 5 becomes Kp 2000 and Ti 900. Any other
 * version 1 pair keeps Kp and multiplies Ti by 10, capped at 65535.
 * Ti 0 stays 0. A version 2 image is never converted again.
 * Older firmware rejects version 2 and loads that firmware's climate
 * defaults.
 *
 * Defaults when no valid image is present:
 *   Kp 2000, Ti 900 s, Td 0, interval 10 s,
 *   close delay 300 s, min on 300 s, min off 300 s,
 *   humidity band 3, dehum floor 68 °F, gain ref 0,
 *   coil on 10 °F, coil off 5 °F, dew margin 20 tenths,
 *   fan minimum run 120 s, DHT pin 1. */

#ifndef CLIMATE_BLOB_H
#define CLIMATE_BLOB_H

#define CLIMATE_EE_ADDR  0x60u
#define CLIMATE_MAGIC    0xC5u
#define CLIMATE_VER      2u
#define CLIMATE_VER_V1   1u
#define CLIMATE_LEN      32u
#define CLIMATE_VALVE_TIMER_MAX_S  3600u  /* 28411 and 28412 */

typedef struct {
    unsigned int  kp_x100;          /* 28401 */
    unsigned int  ti_s;             /* 28402 */
    unsigned int  td_s;             /* 28403 */
    unsigned int  pid_interval_s;   /* 28404 */
    unsigned int  close_delay_s;    /* 28410 */
    unsigned int  min_on_s;         /* 28411 */
    unsigned int  min_off_s;        /* 28412 */
    unsigned char humid_band;       /* 28413 */
    unsigned char dehum_floor_f;    /* 28414 */
    unsigned char gain_ref_f;       /* 28415 */
    unsigned char coil_on_f;        /* 28416 */
    unsigned char coil_off_f;       /* 28417 */
    unsigned int  dew_margin_tf;    /* 28418 */
    unsigned int  fan_min_run_s;    /* 28419 */
    unsigned char dht_pin;          /* 28508 */
} climate_saved_t;

void climate_blob_pack(unsigned char *b, const climate_saved_t *v);

/* Returns 1 and writes the values when magic, version, checksum, and
   the same write limits as holding_set all match. A saved 28411 or
   28412 above 3600 seconds is clamped to 3600. The rest of a valid
   image is still loaded. */
unsigned char climate_blob_unpack(const unsigned char *b, climate_saved_t *v);

#endif
