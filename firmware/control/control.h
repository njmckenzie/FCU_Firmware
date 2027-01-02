/* Hardware-independent FCU control (valve + fan PID + dehumidify).
 *
 * Compiles with SDCC (STM8) and gcc (PC harness). Integer / fixed-point only.
 * Temperatures are tenths of °F (724 = 72.4 °F).
 *
 * Build step 6–7: climate valve open/close, min on/off, freeze guard
 * that closes at once and then starts minimum-off,
 * sensor-fault safe, coil-usefulness, simple PI fan, dehumidify + dew gate.
 * Optional gain scheduling (28415): scale Kp by ref ΔT / (coil − room).
 * Automatic fan stops when the room is satisfied, restarts at 0.1 °F
 * short of the setpoint, and waits if the valve cannot open yet.
 * Once Automatic is satisfied, the valve closes after the close delay.
 * Fixed speeds still stop on the close side of the setpoint band.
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
#define CTRL_BLK_DEW      4u  /* dehum: coil not cold enough vs dew point */
#define CTRL_BLK_FREEZE   8u
#define CTRL_BLK_FAULT   16u
#define CTRL_BLK_VALVE   32u
#define CTRL_BLK_COMFORT 64u  /* heat: coil below param 07 / 28314 floor */

/* 46920 valve_why — why the valve is open or closed (Poll-stable codes) */
#define CTRL_VW_OFF            0u  /* unit off */
#define CTRL_VW_NOT_FITTED     1u  /* param 10 = 0 */
#define CTRL_VW_FAN_ONLY       2u  /* mode fan-only */
#define CTRL_VW_DEHUM_DRY      3u  /* dehum: humidity in band / satisfied */
#define CTRL_VW_DEHUM_FLOOR   15u  /* dehum: room below temperature floor */
#define CTRL_VW_DEHUM_OPEN    16u  /* dehum: humidity above target+band */
#define CTRL_VW_DEHUM_FAULT   17u  /* dehum: DHT22 fault (firmware also → cool) */
#define CTRL_VW_NO_DEMAND      4u  /* within band; no open demand */
#define CTRL_VW_CLOSE_THRESH   5u  /* past close threshold */
#define CTRL_VW_CLOSE_DELAY    6u  /* open; waiting fan-at-min close delay */
#define CTRL_VW_FREEZE         7u  /* freeze guard */
#define CTRL_VW_FAULT_ROOM     8u  /* P4 */
#define CTRL_VW_FAULT_COIL     9u  /* P5 in cool */
#define CTRL_VW_MIN_OFF       10u  /* locked closed (min off) */
#define CTRL_VW_MIN_ON        11u  /* locked open (min on) */
#define CTRL_VW_CLIMATE_OPEN  12u  /* open: past open threshold / holding */
#define CTRL_VW_OVRD_OPEN     13u  /* 28501+28502 force open */
#define CTRL_VW_OVRD_CLOSE    14u  /* 28501+28502 force close */

/* 46921 fan_why — why the fan is running or stopped */
#define CTRL_FW_OFF_UNIT       0u
#define CTRL_FW_OFF_FAULT      1u  /* sensor fault */
#define CTRL_FW_OFF_FREEZE     2u
#define CTRL_FW_OFF_COIL       3u  /* coil not useful */
#define CTRL_FW_OFF_VALVE      4u  /* heat/dehum: valve closed */
#define CTRL_FW_OFF_E0         5u  /* tach fault — firmware may OR this */
#define CTRL_FW_RUN_FIXED      6u  /* fixed Fan button / custom rpm */
#define CTRL_FW_RUN_PI         7u  /* auto PI */
#define CTRL_FW_OFF_SP         8u  /* cool/heat: setpoint stop, fan target 0 */
#define CTRL_FW_RUN_COOL_MIN   8u  /* deprecated alias — same as CTRL_FW_OFF_SP */
#define CTRL_FW_RUN_MIN_HOLD   9u  /* min-run hold */
#define CTRL_FW_RUN_HUNT      10u  /* auto PI, hunting / saturated */
#define CTRL_FW_OFF_DEW       11u  /* dehum: coil above dew-point gate */
#define CTRL_FW_RUN_DEHUM_MIN 12u  /* dehum: min rpm while drying */
#define CTRL_FW_RUN_OVRD      13u  /* 28501+28503 forced fan rpm */
#define CTRL_FW_OFF_COMFORT   14u  /* heat: coil below comfort floor */

/* 46922 status bit flags */
#define CTRL_ST_VALVE_ON       1u
#define CTRL_ST_OVRD           2u
#define CTRL_ST_FREEZE         4u
#define CTRL_ST_CLIMATE_WANT   8u
#define CTRL_ST_FAN_RUN       16u
#define CTRL_ST_PID_HOLD_I    32u
#define CTRL_ST_PID_HUNT      64u
#define CTRL_ST_SAFETY       128u  /* freeze or fault forcing valve closed */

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
    unsigned int  ovrd_fan_rpm;     /* 28503 forced rpm; 0 = force fan off */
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
    unsigned int  ti_s;             /* 28402; integral time s; 0 = P only, store 0 */
    unsigned int  td_s;             /* 28403; stored, no effect */
    unsigned int  pid_interval_s;   /* 28404; default 10 */
    unsigned char gain_ref_f;       /* 28415; ref ΔT °F; 0 = off */
    unsigned char coil_on_f;        /* 28416; default 10 */
    unsigned char coil_off_f;       /* 28417; default 5 */
    unsigned int  fan_min_run_s;    /* 28419; default 120 */
    unsigned char comfort_floor_f;  /* 28314 / param 07; whole °F; 0 = off */
    /* Dehumidify / DHT22 (build step 7) */
    unsigned int  humid_x10;        /* tenths % RH from DHT22 */
    unsigned char humid_tgt;        /* 28329; % RH; default 50 */
    unsigned char humid_band;       /* 28413; % RH; default 3 */
    unsigned char dehum_floor_f;    /* 28414; whole °F; default 68 */
    int           dew_tf;           /* 46816; tenths °F */
    unsigned int  dew_margin_tf;    /* 28418; tenths °F; default 20 */
    unsigned char humid_valid;      /* 1 = DHT22 reading OK */
    unsigned char fault_dht;        /* 46813; 1 = DHT22 fault */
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
    int           pid_err_tf;       /* 46907; signed, negative past SP */
    int           pid_p_tenth;      /* 46908 tenths of % */
    int           pid_i_tenth;      /* 46909 tenths of % */
    long          pid_integ_tenth;  /* stored demand; 1 count = 0.0001 %, 0..1000000 */
    unsigned char pid_mode;         /* last heat/cool mode used by the outer loop */
    unsigned int  pid_out_pct;      /* 46814 0..100 */
    unsigned int  pid_age_s;        /* seconds since last PID step */
    unsigned char climate_want;     /* last climate valve request (debug) */
    /* Status / why codes → Modbus 46920–46929 */
    unsigned char valve_why;        /* 46920 CTRL_VW_* */
    unsigned char fan_why;          /* 46921 CTRL_FW_* */
    unsigned char status_bits;      /* 46922 CTRL_ST_* */
    unsigned char eff_mode;         /* 46923 effective mode */
    int           demand_tf;        /* 46924 high-verb: signed demand tenths °F */
    unsigned char pid_hold_i;       /* anti-windup active */
    unsigned char pid_hunt;         /* hunting / saturated demand */
    signed char   prev_err_sign;    /* for hunt detection */
    unsigned char err_flip_count;
    unsigned char dew_ok;           /* 1 = coil cold enough vs dew (hysteresis) */
    unsigned char fan_sp_want;      /* cool/heat: fixed speeds use SP hyst;
                                       Auto restarts at 0.1 °F short */
    unsigned char auto_sat;         /* 1 = Automatic fan satisfied, stay off */
    unsigned char auto_armed;       /* 1 = Automatic heat/cool state is armed */
    unsigned char auto_emode;       /* heat/cool mode used by the satisfied state */
    unsigned int  auto_zero_s;      /* seconds total demand has stayed 0 */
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

/* Choose the published room temperature and the P4 room-fault flag.
   room_src is parameter 21 / holding 28328: 0 = thermistor, 1 = DHT22.
   therm_ok is 1 when the room thermistor lookup succeeded.
   dht_ok is 1 when the DHT22 reading is valid and not faulted.
   A missing thermistor raises P4 unless the DHT22 is the selected
   healthy room source. When the DHT22 is selected and has failed,
   a good thermistor is used and P4 stays clear. When both are bad,
   P4 is set. Coil faults are not part of this decision. */
void ctrl_select_room(unsigned char room_src,
                      unsigned char therm_ok, int therm_tf,
                      unsigned char dht_ok, int dht_tf,
                      int *room_tf, unsigned char *fault_room);

#ifdef __cplusplus
}
#endif

#endif /* FCU_CONTROL_H */
