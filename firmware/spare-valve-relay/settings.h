/* Settings blob for spare-settings-writes (build step 4).
 *
 * Board EEPROM marking decodes as AT24C02-class (256 bytes, 1-byte
 * word address, 8-byte pages) — not AT24C32 (2-byte address).
 * Store a fixed 32-byte packed image (no C struct padding). */

#ifndef SETTINGS_H
#define SETTINGS_H

#define SETTINGS_MAGIC   0xA5u
#define SETTINGS_VERSION 3u   /* v3: AT24C02 protocol + packed blob */

#define SETTINGS_EE_ADDR 0x00u
#define SETTINGS_BLOB_LEN 32u

/* Packed layout (byte offsets): */
#define SET_OFF_MAGIC      0u
#define SET_OFF_VERSION    1u
#define SET_OFF_ON         2u
#define SET_OFF_MODE       3u
#define SET_OFF_FAN        4u
#define SET_OFF_SP_HI      5u
#define SET_OFF_SP_LO      6u
#define SET_OFF_COOL       7u
#define SET_OFF_HEAT       8u
#define SET_OFF_COMFORT    9u
#define SET_OFF_COOL_STOP  10u
#define SET_OFF_ULTRA      11u
#define SET_OFF_VALVE      12u
#define SET_OFF_UNITS      13u
#define SET_OFF_ADDR       14u
#define SET_OFF_ROOM_SRC   15u
#define SET_OFF_HUMID      16u
#define SET_OFF_FAN_MIN_LO 17u
#define SET_OFF_FAN_MIN_HI 18u
#define SET_OFF_FAN_MAX_LO 19u
#define SET_OFF_FAN_MAX_HI 20u
#define SET_OFF_CUSTOM_LO  21u
#define SET_OFF_CUSTOM_HI  22u
#define SET_OFF_MB_TEMP_F  23u
/* 24..29 reserved */
#define SET_OFF_SUM_LO     30u
#define SET_OFF_SUM_HI     31u
#define SETTINGS_SUM_LEN   30u  /* bytes before checksum */

/* Live RAM copy (not the EEPROM image). */
typedef struct {
    unsigned char on_off;
    unsigned char mode;
    unsigned char fan;
    unsigned char sp_hi_f;
    unsigned char sp_lo_f;
    unsigned char cool_sp_f;
    unsigned char heat_sp_f;
    unsigned char comfort_floor;
    unsigned char cool_stop;
    unsigned char ultra_low;
    unsigned char valve_fitted;
    unsigned char units_f;
    unsigned char mb_addr;
    unsigned char room_src;
    unsigned char humid_tgt;
    unsigned int  fan_min_rpm;
    unsigned int  fan_max_rpm;
    unsigned int  custom_rpm;
    unsigned char mb_temp_f;
} settings_t;

/* EEPROM driver errors (46918). */
#define EE_ERR_NONE        0u
#define EE_ERR_READY       1u
#define EE_ERR_ADDR_NACK   2u
#define EE_ERR_DATA_NACK   3u
#define EE_ERR_READ        4u
#define EE_ERR_VERIFY      5u
#define EE_ERR_LOAD_BAD    6u

#endif
