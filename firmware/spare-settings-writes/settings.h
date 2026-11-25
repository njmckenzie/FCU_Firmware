/* Shared settings for spare-settings-writes (build step 4).
   One EEPROM block: magic + version + fields + checksum.

   IMPORTANT: checksum covers only bytes before `checksum`.
   Do NOT use (sizeof(settings_t) - 2) — the struct has trailing
   padding after `checksum`, so that formula includes the checksum
   field itself and boot always rejects the block (no persist). */

#ifndef SETTINGS_H
#define SETTINGS_H

#include <stddef.h>

#define SETTINGS_MAGIC   0xA5u
#define SETTINGS_VERSION 2u   /* v2: checksum length = offsetof */

/* EEPROM byte address of the block (AT24C32). */
#define SETTINGS_EE_ADDR 0x0000u

typedef struct {
    unsigned char magic;
    unsigned char version;

    unsigned char on_off;       /* 0/1 */
    unsigned char mode;         /* 0 auto … 4 heat */
    unsigned char fan;          /* 2/3/4/6/7 */

    unsigned char sp_hi_f;      /* whole °F */
    unsigned char sp_lo_f;
    unsigned char cool_sp_f;    /* whole °F (Modbus tenths derived) */
    unsigned char heat_sp_f;

    unsigned char comfort_floor; /* param 07 */
    unsigned char cool_stop;     /* param 08 */
    unsigned char ultra_low;     /* param 09 */
    unsigned char valve_fitted;  /* param 10 */
    unsigned char units_f;       /* param 12: 1=°F */
    unsigned char mb_addr;       /* param 14: 1–99 */
    unsigned char room_src;      /* param 21 */
    unsigned char humid_tgt;     /* param 22 */

    unsigned int fan_min_rpm;    /* 28405 */
    unsigned int fan_max_rpm;    /* 28406 */
    unsigned int custom_rpm;     /* 28407 */
    unsigned char mb_temp_f;     /* 28420: 1=tenths °F */

    unsigned char reserved[8];
    unsigned int checksum;       /* sum of bytes before this field */
} settings_t;

#define SETTINGS_SUM_LEN ((unsigned int)offsetof(settings_t, checksum))

#endif
