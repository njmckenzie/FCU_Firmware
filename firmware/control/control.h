/* Hardware-independent FCU control (valve + fan PID).
 *
 * Compiles with SDCC (STM8) and gcc (PC harness). Integer / fixed-point only.
 * Temperatures are tenths of °F (724 = 72.4 °F).
 *
 * First cut (build step 6): climate valve open/close, min on/off, freeze
 * guard, sensor-fault safe, coil-usefulness, simple PI fan for auto.
 * Dehumidify / DHT22 / gain scheduling are follow-ups.
 */

#ifndef FCU_CONTROL_H
#define FCU_CONTROL_H

#ifdef __cplusplus
extern "C" {
#endif

/* Mode (28302) */
#define CTRL_MODE_AUTO   0u
#define CTRL_MODE_COOL   1u
#define CTRL_MODE_DEHUM  2u
#define CTRL_MODE_FAN    3u
#define CTRL_MODE_HEAT   4u

/* Fan setting (28303) — matches existing firmware */
#define CTRL_FAN_ULTRA   1u
#define CTRL_FAN_LOW     2u
#define CTRL_FAN_MED     3u
#define CTRL_FAN_HIGH    4u
#define CTRL_FAN_AUTO    6u
#define CTRL_FAN_CUSTOM  7u

/* 46911 fan-blocked bits (spec) */
#define CTRL_BLK_COIL     1u
#define CTRL_BLK_MIN_RUN  2u
#define CTRL_BLK_DEW      4u  /* reserved; DHT22 step */
#define CTRL_BLK_FREEZE   8u
#define CTRL_BLK_FAULT   16u
#define CTRL_BLK_VALVE   32u

/* Freeze guard (cooling / dehumidify), tenths °F */
#define CTRL_FREEZE_CLOSE_TF  360  /* 36.0 °F — force valve closed */
#define CTRL_FREEZE_OPEN_TF   410  /* 41.0 °F — allow reopen */

#define CTRL_OVRD_TIMEOUT_S   1800u  /* 30 min; 28501 auto-clear */

/* Live inputs to the controller (from sensors / settings / Modbus). */
typedef struct {
    unsigned char on_off;           /* 28301 */
    unsigned char mode;             /* 28302 */
    unsigned char fan;              /* 28303 */
    int           room_tf;          /* tenths °F */
    int           coil_tf;          /* tenths °F */
    unsigned char cool_sp_f;        /* whole °F */
    unsigned char heat_sp_f;        /* whole °F */
    unsigned char valve_fitted;     /* 28317 */
    unsigned char fault_room;       /* 1 = P4 */
    unsigned char fault_coil;       /* 1 = P5 */
    unsigned char ovrd_en;          /* 28501 */
    unsigned char ovrd_valve;       /* 28502 forced 0/1 */
    unsigned int  open_thresh_tf;   /* 28408; default 5 */
    unsigned int  close_thresh_tf;  /* 28409; default 3 */
    unsigned int  close_delay_s;    /* 28410; default 300 */
    unsigned int  min_on_s;         /* 28411; default 300 */
    unsigned int  min_off_s;        /* 28412; default 300 */
    unsigned int  fan_min_rpm;      /* 28405 */
    unsigned int  fan_max_rpm;      /* 28406 */
    unsigned int  custom_rpm;       /* 28407 */
    unsigned int  fan_meas_rpm;     /* tach; for "at min" close delay */
    unsigned int  kp_x100;          /* 28401; Kp × 0.01 %/°F */
    unsigned int  ti_s;             /* 28402; integral time s; 0 = P only */
    unsigned int  td_s;             /* 28403; unused (0) */
    unsigned int  pid_interval_s;   /* 28404; default 10 */
    unsigned char coil_on_f;        /* 28416; default 10 */
    unsigned char coil_off_f;       /* 28417; default 5 */
    unsigned int  fan_min_run_s;    /* 28419; default 120 */
} ctrl_in_t;

/* Persistent controller state (one instance in firmware / harness). */
typedef struct {
    unsigned char valve_on;         /* after min locks — drive PB4 */
    unsigned char valve_want;       /* requested before / during lock */
    unsigned int  valve_lock_s;     /* min on/off remaining */
    unsigned int  ovrd_remain_s;    /* 28501 countdown */
    unsigned char freeze_latched;   /* 1 until coil above reopen */
    unsigned int  at_min_s;         /* seconds fan held at minimum */
    unsigned char fan_allowed;      /* coil-usefulness result */
    unsigned int  fan_run_s;        /* seconds since fan last started */
    unsigned int  fan_target_rpm;
    unsigned char fan_run;          /* 1 = want closed-loop fan */
    unsigned char blocked;          /* 46911 bits */
    int           pid_err_tf;       /* 46907 */
    int           pid_p_tenth;      /* 46908 tenths of % */
    int           pid_i_tenth;      /* 46909 tenths of % */
    int           pid_integ_tenth;  /* integrator state */
    unsigned int  pid_out_pct;      /* 46814 0..100 */
    unsigned int  pid_age_s;        /* seconds since last PID step */
    unsigned char climate_want;     /* last climate valve request (debug) */
} ctrl_state_t;

/* Fill ctrl_in_t with production starting points from the spec. */
void ctrl_in_defaults(ctrl_in_t *in);

/* Reset state: valve closed, fan off, override clear. */
void ctrl_init(ctrl_state_t *st);

/* Call once per second. Updates valve timers, override timeout,
   freeze latch, coil usefulness, valve want, and applies drive. */
void ctrl_tick_1s(ctrl_state_t *st, const ctrl_in_t *in);

/* Call every pid_interval_s (or from harness each step). Updates
   PI output and auto fan target. Safe to call every 1 s; it paces
   itself with pid_age_s. */
void ctrl_tick_pid(ctrl_state_t *st, const ctrl_in_t *in);

/* Effective heat/cool action for current mode (auto picks by setpoints).
   Returns CTRL_MODE_COOL or CTRL_MODE_HEAT, else mode as-is. */
unsigned char ctrl_effective_mode(const ctrl_in_t *in);

#ifdef __cplusplus
}
#endif

#endif /* FCU_CONTROL_H */
