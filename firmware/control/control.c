/* See control.h — pure integer control for STM8 + PC harness. */

#include "control.h"

/* ---- helpers ---- */

static int iabs(int x)
{
    return (x < 0) ? -x : x;
}

static unsigned int uclamp(unsigned int v, unsigned int lo, unsigned int hi)
{
    if (v < lo) {
        return lo;
    }
    if (v > hi) {
        return hi;
    }
    return v;
}

static int iclamp(int v, int lo, int hi)
{
    if (v < lo) {
        return lo;
    }
    if (v > hi) {
        return hi;
    }
    return v;
}

void ctrl_select_room(unsigned char room_src,
                      unsigned char therm_ok, int therm_tf,
                      unsigned char dht_ok, int dht_tf,
                      int *room_tf, unsigned char *fault_room)
{
    if (room_src == 1u && dht_ok != 0u) {
        *room_tf = dht_tf;
        *fault_room = 0u;
        return;
    }
    if (therm_ok != 0u) {
        *room_tf = therm_tf;
        *fault_room = 0u;
        return;
    }
    *room_tf = therm_tf;
    *fault_room = 1u;
}

void ctrl_in_defaults(ctrl_in_t *in)
{
    in->on_off = 1u;
    in->mode = CTRL_MODE_COOL;
    in->fan = CTRL_FAN_AUTO;
    in->room_tf = 720;          /* 72.0 °F */
    in->coil_tf = 500;          /* 50.0 °F */
    in->cool_sp_f = 72u;
    in->heat_sp_f = 68u;
    in->valve_fitted = 1u;
    in->fault_room = 0u;
    in->fault_coil = 0u;
    in->ovrd_en = 0u;
    in->ovrd_valve = 0u;
    in->ovrd_fan_rpm = 0u;
    in->open_thresh_tf = 5u;    /* 0.5 °F */
    in->close_thresh_tf = 3u;   /* 0.3 °F */
    in->close_delay_s = 300u;
    in->min_on_s = 300u;
    in->min_off_s = 300u;
    in->fan_min_rpm = 500u;
    in->fan_max_rpm = 1600u;
    in->custom_rpm = 1000u;
    in->fan_meas_rpm = 0u;
    in->kp_x100 = 2000u;        /* 20.00 % fan per °F */
    in->ti_s = 900u;            /* integral time, seconds */
    in->td_s = 0u;
    in->pid_interval_s = 10u;
    in->gain_ref_f = 0u;        /* 28415 off until tuned */
    in->coil_on_f = 10u;
    in->coil_off_f = 5u;
    in->fan_min_run_s = 120u;
    in->comfort_floor_f = 0u;   /* param 07 / 28314 off */
    in->humid_x10 = 500u;       /* 50.0 % RH */
    in->humid_tgt = 50u;
    in->humid_band = 3u;
    in->dehum_floor_f = 68u;
    in->dew_tf = 500;           /* placeholder until DHT22 */
    in->dew_margin_tf = 20u;    /* 2.0 °F */
    in->humid_valid = 1u;
    in->fault_dht = 0u;
}

void ctrl_init(ctrl_state_t *st)
{
    st->valve_on = 0u;
    st->valve_want = 0u;
    st->valve_lock_s = 0u;
    st->ovrd_remain_s = 0u;
    st->freeze_latched = 0u;
    st->at_min_s = 0u;
    st->fan_allowed = 0u;
    st->fan_run_s = 0u;
    st->fan_target_rpm = 0u;
    st->fan_run = 0u;
    st->blocked = 0u;
    st->pid_err_tf = 0;
    st->pid_p_tenth = 0;
    st->pid_i_tenth = 0;
    st->pid_integ_tenth = 0L;
    st->pid_mode = 0u;
    st->pid_out_pct = 0u;
    st->pid_age_s = 0u;
    st->climate_want = 0u;
    st->valve_why = CTRL_VW_OFF;
    st->fan_why = CTRL_FW_OFF_UNIT;
    st->status_bits = 0u;
    st->eff_mode = CTRL_MODE_FAN;
    st->demand_tf = 0;
    st->pid_hold_i = 0u;
    st->pid_hunt = 0u;
    st->prev_err_sign = 0;
    st->err_flip_count = 0u;
    st->dew_ok = 0u;
    st->fan_sp_want = 0u;
    st->auto_sat = 0u;
    st->auto_armed = 0u;
    st->auto_emode = 0u;
    st->auto_zero_s = 0u;
}

unsigned char ctrl_effective_mode(const ctrl_in_t *in)
{
    int room_f;
    int mid;

    if (in->mode == CTRL_MODE_AUTO) {
        /* Auto: cool if room above cool SP, heat if below heat SP,
           else fan-only (no valve). */
        room_f = in->room_tf / 10;
        if (room_f >= (int)in->cool_sp_f) {
            return CTRL_MODE_COOL;
        }
        if (room_f <= (int)in->heat_sp_f) {
            return CTRL_MODE_HEAT;
        }
        mid = ((int)in->cool_sp_f + (int)in->heat_sp_f) / 2;
        if (room_f > mid) {
            return CTRL_MODE_COOL;
        }
        if (room_f < mid) {
            return CTRL_MODE_HEAT;
        }
        return CTRL_MODE_FAN;
    }
    return in->mode;
}

/* Setpoint for the active heat/cool action, whole °F → tenths. */
static int setpoint_tf(const ctrl_in_t *in, unsigned char emode)
{
    if (emode == CTRL_MODE_HEAT) {
        return (int)in->heat_sp_f * 10;
    }
    return (int)in->cool_sp_f * 10;
}

/* Dehumidify valve: humidity band + temperature floor.
   Returns 0 or 1. Sets valve_why hint via climate path in ctrl_set_reasons. */
static unsigned char dehum_valve_want(ctrl_state_t *st, const ctrl_in_t *in)
{
    int rh;
    int tgt;
    int band;
    int room_f;
    unsigned char open_req;
    unsigned char close_req;

    if (in->fault_dht != 0u || in->humid_valid == 0u) {
        return 0u;
    }

    room_f = in->room_tf / 10;
    if (room_f < (int)in->dehum_floor_f) {
        return 0u; /* too cold to dehumidify */
    }

    rh = (int)((in->humid_x10 + 5u) / 10u); /* nearest whole % */
    tgt = (int)in->humid_tgt;
    band = (int)in->humid_band;

    open_req = (rh > (tgt + band)) ? 1u : 0u;
    close_req = (rh < (tgt - band)) ? 1u : 0u;

    if (st->valve_on != 0u || st->valve_want != 0u) {
        if (close_req != 0u) {
            return 0u;
        }
        return 1u; /* hold open while RH still above close band */
    }
    return open_req;
}

/* Climate valve request before override / freeze / faults.
   Returns 0 or 1. */
static unsigned char climate_valve_want(ctrl_state_t *st, const ctrl_in_t *in,
                                        unsigned char emode)
{
    int sp_tf;
    int err; /* positive = need conditioning (too warm in cool, too cold in heat) */
    unsigned char open_req;
    unsigned char close_req;
    unsigned char at_min;
    unsigned char use_close_delay;

    if (in->on_off == 0u || in->valve_fitted == 0u) {
        return 0u;
    }
    if (emode == CTRL_MODE_FAN) {
        return 0u;
    }
    if (emode == CTRL_MODE_DEHUM) {
        return dehum_valve_want(st, in);
    }
    if (emode != CTRL_MODE_COOL && emode != CTRL_MODE_HEAT) {
        return 0u;
    }

    sp_tf = setpoint_tf(in, emode);
    if (emode == CTRL_MODE_COOL) {
        err = in->room_tf - sp_tf; /* + = room warmer than SP */
    } else {
        err = sp_tf - in->room_tf; /* + = room colder than SP */
    }

    open_req = (err >= (int)in->open_thresh_tf) ? 1u : 0u;
    close_req = (err <= -((int)in->close_thresh_tf)) ? 1u : 0u;

    /* Automatic fan requests the valve open as soon as it is not
       satisfied, including a restart that is only 0.1 °F short of the
       setpoint. It does not wait for the 0.5 °F open threshold.
       Minimum on and off times still apply later to a normal close.
       Faults and freeze close the valve at once. */
    if (in->fan == CTRL_FAN_AUTO
        && st->auto_armed != 0u
        && st->auto_sat == 0u) {
        return 1u;
    }
    if (in->fan == CTRL_FAN_AUTO
        && st->fan_run != 0u
        && st->fan_target_rpm > 0u) {
        return 1u;
    }

    /* Once Automatic is satisfied, close the valve after the close
       delay. The room does not have to stay past the close threshold.
       A restart still requests the valve open. */
    if (in->fan == CTRL_FAN_AUTO
        && st->auto_armed != 0u
        && st->auto_sat != 0u) {
        at_min = 0u;
        if (st->fan_run != 0u && in->fan_meas_rpm <= in->fan_min_rpm + 50u) {
            at_min = 1u;
        }
        if (st->fan_run == 0u && st->valve_on != 0u) {
            at_min = 1u;
        }
        if (st->valve_on != 0u || st->valve_want != 0u) {
            if (at_min != 0u && st->at_min_s >= in->close_delay_s) {
                return 0u;
            }
            return 1u;
        }
        return 0u;
    }

    /* Auto fan uses close-delay at minimum; fixed speeds use simple on/off. */
    use_close_delay = (in->fan == CTRL_FAN_AUTO) ? 1u : 0u;
    at_min = 0u;
    if (st->fan_run != 0u && in->fan_meas_rpm <= in->fan_min_rpm + 50u) {
        at_min = 1u;
    }
    if (st->fan_run == 0u && st->valve_on != 0u) {
        /* Valve open but fan held off — treat as "at min" for close path. */
        at_min = 1u;
    }

    if (st->valve_on != 0u || st->valve_want != 0u) {
        /* Currently open (or wanting open): close when past close threshold. */
        if (close_req != 0u) {
            if (use_close_delay == 0u) {
                return 0u;
            }
            if (at_min != 0u && st->at_min_s >= in->close_delay_s) {
                return 0u;
            }
        }
        return 1u; /* hold open until close condition met */
    }

    /* Currently closed: open when past open threshold. */
    if (open_req != 0u) {
        return 1u;
    }
    return 0u;
}

static void valve_drive_locked(ctrl_state_t *st, unsigned char on,
                               unsigned int min_on_s, unsigned int min_off_s)
{
    on = (on != 0u) ? 1u : 0u;
    st->valve_want = on;
    if (st->valve_lock_s != 0u) {
        return;
    }
    if (st->valve_on == on) {
        return;
    }
    st->valve_on = on;
    if (on != 0u) {
        st->valve_lock_s = min_on_s;
    } else {
        st->valve_lock_s = min_off_s;
    }
}

/* Safety may force the valve closed even during override.
   A freeze, a room fault, or a cooling or dehumidify coil fault
   closes at once, including while minimum-on is still running. */
static unsigned char safety_force_close(ctrl_state_t *st, const ctrl_in_t *in,
                                        unsigned char emode)
{
    unsigned char coolish;

    coolish = (emode == CTRL_MODE_COOL || emode == CTRL_MODE_DEHUM
               || in->mode == CTRL_MODE_COOL
               || in->mode == CTRL_MODE_DEHUM) ? 1u : 0u;

    if (in->fault_room != 0u) {
        return 1u;
    }
    /* Coil fault in cooling: close valve (spec safety). */
    if (in->fault_coil != 0u && coolish != 0u) {
        return 1u;
    }

    if (coolish != 0u && in->fault_coil == 0u) {
        if (in->coil_tf <= CTRL_FREEZE_CLOSE_TF) {
            st->freeze_latched = 1u;
        } else if (in->coil_tf >= CTRL_FREEZE_OPEN_TF) {
            st->freeze_latched = 0u;
        }
        if (st->freeze_latched != 0u) {
            return 1u;
        }
    } else {
        st->freeze_latched = 0u;
    }
    return 0u;
}

static unsigned int fixed_fan_rpm(const ctrl_in_t *in)
{
    switch (in->fan) {
    case CTRL_FAN_ULTRA:
        return in->fan_min_rpm;
    case CTRL_FAN_LOW:
        return 1000u;
    case CTRL_FAN_MED:
        return 1300u;
    case CTRL_FAN_HIGH:
        return 1600u;
    case CTRL_FAN_CUSTOM:
        return in->custom_rpm;
    default:
        return in->fan_min_rpm;
    }
}

static void update_coil_useful(ctrl_state_t *st, const ctrl_in_t *in,
                               unsigned char emode)
{
    int dtf;
    unsigned char useful_on;
    unsigned char useful_off;
    unsigned char want;

    useful_on = 0u;
    useful_off = 0u;

    /* Heat and cool invert ΔT. Drop a latched allow from the other mode
       so a hot coil that was useful for heat cannot enable cool fan. */
    if ((emode == CTRL_MODE_HEAT || emode == CTRL_MODE_COOL)
        && (st->eff_mode == CTRL_MODE_HEAT || st->eff_mode == CTRL_MODE_COOL)
        && emode != st->eff_mode) {
        st->fan_allowed = 0u;
        st->fan_run_s = 0u;
    }

    if (emode == CTRL_MODE_HEAT) {
        dtf = in->coil_tf - in->room_tf;
        if (dtf >= (int)in->coil_on_f * 10) {
            useful_on = 1u;
        }
        if (dtf <= (int)in->coil_off_f * 10) {
            useful_off = 1u;
        }
    } else if (emode == CTRL_MODE_COOL) {
        dtf = in->room_tf - in->coil_tf;
        if (dtf >= (int)in->coil_on_f * 10) {
            useful_on = 1u;
        }
        if (dtf <= (int)in->coil_off_f * 10) {
            useful_off = 1u;
        }
    } else if (emode == CTRL_MODE_DEHUM) {
        /* Dehum fan uses dew-point gate, not coil ΔT usefulness. */
        st->fan_allowed = 1u;
        return;
    } else {
        /* Fan-only: allow fan. */
        st->fan_allowed = 1u;
        return;
    }

    if (st->fan_allowed == 0u) {
        if (useful_on != 0u) {
            st->fan_allowed = 1u;
            st->fan_run_s = 0u;
        }
    } else {
        want = 1u;
        if (useful_off != 0u) {
            /* Min-run hold only while the fan is actually running.
               If the fan is already off, clear immediately — otherwise a
               latched allow (e.g. heat useful, no SP demand) keeps the fan
               unblocked when cool demand arrives with a hot coil. */
            if (st->fan_run == 0u
                || st->fan_run_s >= in->fan_min_run_s) {
                want = 0u;
            }
        }
        st->fan_allowed = want;
    }
}

/* Dew-point fan gate for dehumidify (1 °F hysteresis on margin). */
static void update_dew_gate(ctrl_state_t *st, const ctrl_in_t *in)
{
    int limit_tf;
    int clear_tf;

    if (in->humid_valid == 0u || in->fault_dht != 0u) {
        st->dew_ok = 0u;
        return;
    }
    /* Coil must be at least dew_margin below room dew point. */
    limit_tf = in->dew_tf - (int)in->dew_margin_tf;
    clear_tf = limit_tf + 10; /* +1.0 °F hysteresis */
    if (st->dew_ok == 0u) {
        if (in->coil_tf <= limit_tf) {
            st->dew_ok = 1u;
        }
    } else {
        if (in->coil_tf > clear_tf) {
            st->dew_ok = 0u;
        }
    }
}

/* Demand = how far past SP the demand way (cool: room−SP; heat: SP−room). */
static int demand_tenths(const ctrl_in_t *in, unsigned char emode)
{
    int sp_tf;

    if (emode == CTRL_MODE_HEAT) {
        sp_tf = (int)in->heat_sp_f * 10;
        return sp_tf - in->room_tf;
    }
    if (emode == CTRL_MODE_COOL) {
        sp_tf = (int)in->cool_sp_f * 10;
        return in->room_tf - sp_tf;
    }
    return 0;
}

/* Automatic fan still stops at once a full 1.0 °F past the setpoint. */
#define CTRL_AUTO_HOLD_PAST_TF  10
/* Past the close threshold, zero total demand must last this long. */
#define CTRL_AUTO_SAT_ZERO_S    120u
/* Once satisfied, Automatic restarts at 0.1 °F short of the setpoint. */
#define CTRL_AUTO_RESTART_TF    1

static void auto_sat_disarm(ctrl_state_t *st)
{
    st->auto_sat = 0u;
    st->auto_armed = 0u;
    st->auto_emode = 0u;
    st->auto_zero_s = 0u;
}

static void auto_sat_enter(ctrl_state_t *st, int demand)
{
    st->auto_armed = 1u;
    st->auto_zero_s = 0u;
    if (demand > 0) {
        st->auto_sat = 0u;
    } else {
        st->auto_sat = 1u;
        st->pid_integ_tenth = 0L;
        st->pid_i_tenth = 0;
        st->pid_out_pct = 0u;
    }
}

/* Cool/Heat fan SP latch.
   Fixed speeds still use the same open/close thresholds as the valve.
   Automatic fan enters a satisfied stop, then restarts when the room
   is 0.1 °F short of the setpoint. Fan-only and dehum leave
   fan_sp_want = 1. */
static void update_fan_sp_want(ctrl_state_t *st, const ctrl_in_t *in,
                               unsigned char emode)
{
    int demand;

    if (in->on_off == 0u
        || in->fan != CTRL_FAN_AUTO
        || (emode != CTRL_MODE_COOL && emode != CTRL_MODE_HEAT)) {
        auto_sat_disarm(st);
    }

    if (emode != CTRL_MODE_COOL && emode != CTRL_MODE_HEAT) {
        st->fan_sp_want = 1u;
        return;
    }
    demand = demand_tenths(in, emode);
    if (in->fan == CTRL_FAN_AUTO) {
        if (st->auto_armed == 0u || st->auto_emode != emode) {
            st->auto_emode = emode;
            auto_sat_enter(st, demand);
        } else if (st->auto_sat != 0u) {
            if (demand >= CTRL_AUTO_RESTART_TF) {
                st->auto_sat = 0u;
                st->auto_zero_s = 0u;
            } else {
                st->pid_integ_tenth = 0L;
                st->pid_i_tenth = 0;
                st->pid_out_pct = 0u;
            }
        } else if (demand <= -CTRL_AUTO_HOLD_PAST_TF) {
            st->auto_sat = 1u;
            st->auto_zero_s = 0u;
            st->pid_integ_tenth = 0L;
            st->pid_i_tenth = 0;
            st->pid_out_pct = 0u;
        } else if (demand <= -((int)in->close_thresh_tf)
                   && st->pid_out_pct == 0u) {
            if (st->auto_zero_s < 65535u) {
                st->auto_zero_s++;
            }
            if (st->auto_zero_s >= CTRL_AUTO_SAT_ZERO_S) {
                st->auto_sat = 1u;
                st->auto_zero_s = 0u;
                st->pid_integ_tenth = 0L;
                st->pid_i_tenth = 0;
            }
        } else {
            st->auto_zero_s = 0u;
        }
        st->fan_sp_want = (st->auto_sat != 0u) ? 0u : 1u;
        return;
    }
    if (st->fan_sp_want != 0u) {
        if (demand <= -((int)in->close_thresh_tf)) {
            st->fan_sp_want = 0u;
        }
    } else {
        if (demand >= (int)in->open_thresh_tf) {
            st->fan_sp_want = 1u;
        }
    }
}

static void update_fan_command(ctrl_state_t *st, const ctrl_in_t *in,
                               unsigned char emode)
{
    unsigned char blk;
    unsigned int target;
    unsigned char run;
    int rh;
    unsigned char humid_high;
    unsigned char climate;

    blk = 0u;
    run = 0u;
    target = 0u;
    climate = (emode == CTRL_MODE_COOL || emode == CTRL_MODE_HEAT) ? 1u : 0u;

    if (in->on_off == 0u) {
        st->blocked = 0u;
        st->fan_target_rpm = 0u;
        st->fan_run = 0u;
        st->at_min_s = 0u;
        st->fan_sp_want = 0u;
        auto_sat_disarm(st);
        st->fan_why = CTRL_FW_OFF_UNIT;
        return;
    }

    if (in->fault_room != 0u || in->fault_coil != 0u) {
        blk = (unsigned char)(blk | CTRL_BLK_FAULT);
    }
    if (st->freeze_latched != 0u) {
        blk = (unsigned char)(blk | CTRL_BLK_FREEZE);
    }
    if (st->fan_allowed == 0u
        && (emode == CTRL_MODE_HEAT || emode == CTRL_MODE_COOL)) {
        blk = (unsigned char)(blk | CTRL_BLK_COIL);
    }
    /* Heating comfort floor (param 07 / 28314): absolute coil °F gate.
       0 = off. Blocks even when ΔT usefulness would allow the fan. */
    if (emode == CTRL_MODE_HEAT && in->comfort_floor_f != 0u
        && in->coil_tf < ((int)in->comfort_floor_f * 10)) {
        blk = (unsigned char)(blk | CTRL_BLK_COMFORT);
    }
    if (st->valve_on == 0u && emode == CTRL_MODE_HEAT) {
        /* Heating: fan stops when valve closed (once coil not useful). */
        if (st->fan_allowed == 0u) {
            blk = (unsigned char)(blk | CTRL_BLK_VALVE);
        }
    }
    if (emode == CTRL_MODE_DEHUM) {
        update_dew_gate(st, in);
        rh = (int)((in->humid_x10 + 5u) / 10u);
        humid_high = (rh > (int)in->humid_tgt) ? 1u : 0u;
        /* Fan at min only while valve open AND RH > target AND dew gate OK. */
        if (st->valve_on == 0u) {
            blk = (unsigned char)(blk | CTRL_BLK_VALVE);
        }
        if (st->dew_ok == 0u) {
            blk = (unsigned char)(blk | CTRL_BLK_DEW);
        }
        if (humid_high == 0u) {
            /* Treat satisfied humidity like valve closed for fan stop. */
            blk = (unsigned char)(blk | CTRL_BLK_VALVE);
        }
        if (in->fault_dht != 0u || in->humid_valid == 0u) {
            blk = (unsigned char)(blk | CTRL_BLK_FAULT);
        }
    }

    if (emode == CTRL_MODE_DEHUM) {
        if ((blk & (CTRL_BLK_FAULT | CTRL_BLK_VALVE | CTRL_BLK_DEW
                    | CTRL_BLK_FREEZE)) != 0u) {
            run = 0u;
            target = 0u;
        } else {
            run = 1u;
            target = in->fan_min_rpm;
        }
    } else if (climate != 0u && st->fan_sp_want == 0u) {
        /* Setpoint achieved (close side of hysteresis) → fan off.
           No Cool “valve closed → min rpm” path. */
        run = 0u;
        target = 0u;
    } else if (climate != 0u && in->fan == CTRL_FAN_AUTO
               && in->valve_fitted != 0u && st->valve_on == 0u) {
        /* Automatic waits for the valve, including minimum-off time.
           Fixed speeds do not use this wait. */
        run = 0u;
        target = 0u;
        st->pid_integ_tenth = 0L;
        st->pid_i_tenth = 0;
        st->pid_out_pct = 0u;
        blk = (unsigned char)(blk | CTRL_BLK_VALVE);
    } else if ((blk & (CTRL_BLK_FAULT | CTRL_BLK_COIL | CTRL_BLK_VALVE
                       | CTRL_BLK_FREEZE | CTRL_BLK_COMFORT)) != 0u) {
        if (climate != 0u && (blk & CTRL_BLK_COIL) != 0u
            && st->fan_run_s > 0u
            && st->fan_run_s < in->fan_min_run_s
            && (blk & (CTRL_BLK_FAULT | CTRL_BLK_FREEZE
                       | CTRL_BLK_COMFORT)) == 0u) {
            /* Min-run hold while usefulness drops (still have SP demand).
               Comfort floor never holds — do not blow cold air. */
            run = 1u;
            target = in->fan_min_rpm;
            blk = (unsigned char)(blk | CTRL_BLK_MIN_RUN);
            blk = (unsigned char)(blk & (unsigned char)~CTRL_BLK_COIL);
        } else {
            run = 0u;
            target = 0u;
        }
    } else {
        run = 1u;
        if (in->fan == CTRL_FAN_AUTO) {
            unsigned int interval;

            /* Map PID 0..100 % → min..max rpm. */
            target = in->fan_min_rpm
                + (unsigned int)(((unsigned long)(in->fan_max_rpm - in->fan_min_rpm)
                                  * (unsigned long)st->pid_out_pct) / 100ul);
            /* A climate start begins at minimum speed. Leftover demand
               or a coil gate that has just opened must not jump high. */
            interval = in->pid_interval_s;
            if (interval == 0u) {
                interval = 10u;
            }
            if (climate != 0u
                && (st->fan_run == 0u || st->fan_run_s < interval)) {
                target = in->fan_min_rpm;
            }
        } else {
            target = fixed_fan_rpm(in);
        }
        if (target < in->fan_min_rpm) {
            target = in->fan_min_rpm;
        }
        if (target > in->fan_max_rpm) {
            target = in->fan_max_rpm;
        }
    }

    /* Track time at minimum for valve close delay. */
    if (run != 0u && target <= in->fan_min_rpm + 50u) {
        if (st->at_min_s < 65535u) {
            st->at_min_s++;
        }
    } else if (run != 0u) {
        st->at_min_s = 0u;
    } else {
        /* Fan off while valve open still counts toward close delay. */
        if (st->valve_on != 0u && st->at_min_s < 65535u) {
            st->at_min_s++;
        } else if (st->valve_on == 0u) {
            st->at_min_s = 0u;
        }
    }

    if (run != 0u) {
        if (st->fan_run == 0u) {
            st->fan_run_s = 0u;
        } else if (st->fan_run_s < 65535u) {
            st->fan_run_s++;
        }
    } else {
        st->fan_run_s = 0u;
    }

    /* Bench override (28501 + 28503): force fan target regardless of
       climate temperatures. Freeze guard and sensor faults still win. */
    if (in->ovrd_en != 0u && st->ovrd_remain_s > 0u) {
        if ((blk & (CTRL_BLK_FAULT | CTRL_BLK_FREEZE)) != 0u) {
            run = 0u;
            target = 0u;
        } else if (in->ovrd_fan_rpm == 0u) {
            run = 0u;
            target = 0u;
            blk = 0u;
        } else {
            run = 1u;
            target = in->ovrd_fan_rpm;
            if (target > in->fan_max_rpm) {
                target = in->fan_max_rpm;
            }
            blk = 0u;
        }
    }

    st->blocked = blk;
    st->fan_target_rpm = target;
    st->fan_run = run;

    /* Provisional fan_why; ctrl_set_reasons may refine (hunt / E0). */
    if (in->ovrd_en != 0u && st->ovrd_remain_s > 0u
        && (blk & (CTRL_BLK_FAULT | CTRL_BLK_FREEZE)) == 0u) {
        if (run != 0u) {
            st->fan_why = CTRL_FW_RUN_OVRD;
        } else {
            st->fan_why = CTRL_FW_OFF_UNIT;
        }
    } else if (run == 0u) {
        if ((blk & CTRL_BLK_FAULT) != 0u) {
            st->fan_why = CTRL_FW_OFF_FAULT;
        } else if ((blk & CTRL_BLK_FREEZE) != 0u) {
            st->fan_why = CTRL_FW_OFF_FREEZE;
        } else if ((blk & CTRL_BLK_DEW) != 0u) {
            st->fan_why = CTRL_FW_OFF_DEW;
        } else if ((blk & CTRL_BLK_COMFORT) != 0u) {
            st->fan_why = CTRL_FW_OFF_COMFORT;
        } else if ((blk & CTRL_BLK_COIL) != 0u) {
            st->fan_why = CTRL_FW_OFF_COIL;
        } else if ((blk & CTRL_BLK_VALVE) != 0u) {
            st->fan_why = CTRL_FW_OFF_VALVE;
        } else if (climate != 0u && st->fan_sp_want == 0u) {
            st->fan_why = CTRL_FW_OFF_SP;
        } else {
            st->fan_why = CTRL_FW_OFF_UNIT;
        }
    } else if ((blk & CTRL_BLK_MIN_RUN) != 0u) {
        st->fan_why = CTRL_FW_RUN_MIN_HOLD;
    } else if (emode == CTRL_MODE_DEHUM) {
        st->fan_why = CTRL_FW_RUN_DEHUM_MIN;
    } else if (in->fan == CTRL_FAN_AUTO) {
        st->fan_why = (st->pid_hunt != 0u) ? CTRL_FW_RUN_HUNT : CTRL_FW_RUN_PI;
    } else {
        st->fan_why = CTRL_FW_RUN_FIXED;
    }
}

static void ctrl_set_reasons(ctrl_state_t *st, const ctrl_in_t *in,
                             unsigned char emode, unsigned char force_close)
{
    unsigned char ovrd_active;
    unsigned char bits;
    int demand;
    unsigned char close_req;
    unsigned char use_close_delay;

    ovrd_active = (in->ovrd_en != 0u && st->ovrd_remain_s > 0u) ? 1u : 0u;
    demand = demand_tenths(in, emode);
    st->demand_tf = demand;
    st->eff_mode = emode;

    close_req = (demand <= -((int)in->close_thresh_tf)) ? 1u : 0u;
    use_close_delay = (in->fan == CTRL_FAN_AUTO) ? 1u : 0u;

    /* ---- valve_why (priority: safety → off → override → lock → climate) ---- */
    if (in->fault_room != 0u) {
        st->valve_why = CTRL_VW_FAULT_ROOM;
    } else if (st->freeze_latched != 0u) {
        st->valve_why = CTRL_VW_FREEZE;
    } else if (in->fault_coil != 0u
               && (emode == CTRL_MODE_COOL || emode == CTRL_MODE_DEHUM
                   || in->mode == CTRL_MODE_COOL
                   || in->mode == CTRL_MODE_DEHUM)) {
        st->valve_why = CTRL_VW_FAULT_COIL;
    } else if (in->on_off == 0u) {
        st->valve_why = CTRL_VW_OFF;
    } else if (in->valve_fitted == 0u) {
        st->valve_why = CTRL_VW_NOT_FITTED;
    } else if (ovrd_active != 0u) {
        if (st->valve_lock_s != 0u && st->valve_want != st->valve_on) {
            st->valve_why = (st->valve_on != 0u) ? CTRL_VW_MIN_ON
                                                 : CTRL_VW_MIN_OFF;
        } else if (st->valve_on != 0u) {
            st->valve_why = CTRL_VW_OVRD_OPEN;
        } else {
            st->valve_why = CTRL_VW_OVRD_CLOSE;
        }
    } else if (emode == CTRL_MODE_FAN) {
        st->valve_why = CTRL_VW_FAN_ONLY;
    } else if (emode == CTRL_MODE_DEHUM) {
        if (in->fault_dht != 0u || in->humid_valid == 0u) {
            st->valve_why = CTRL_VW_DEHUM_FAULT;
        } else if ((in->room_tf / 10) < (int)in->dehum_floor_f) {
            st->valve_why = CTRL_VW_DEHUM_FLOOR;
        } else if (st->valve_on != 0u) {
            st->valve_why = CTRL_VW_DEHUM_OPEN;
        } else {
            st->valve_why = CTRL_VW_DEHUM_DRY;
        }
    } else if (st->valve_lock_s != 0u && st->valve_want != st->valve_on) {
        st->valve_why = (st->valve_on != 0u) ? CTRL_VW_MIN_ON : CTRL_VW_MIN_OFF;
    } else if (st->valve_on != 0u) {
        if (in->fan == CTRL_FAN_AUTO
            && st->fan_run != 0u
            && st->fan_target_rpm > 0u) {
            /* Auto hold keeps the valve open while the fan is running. */
            st->valve_why = CTRL_VW_CLIMATE_OPEN;
        } else if (in->fan == CTRL_FAN_AUTO
                   && st->auto_sat != 0u
                   && st->at_min_s < in->close_delay_s) {
            /* Satisfied Automatic fan waits out the close delay. */
            st->valve_why = CTRL_VW_CLOSE_DELAY;
        } else if (close_req != 0u && use_close_delay != 0u
            && st->at_min_s < in->close_delay_s) {
            st->valve_why = CTRL_VW_CLOSE_DELAY;
        } else if (close_req != 0u && use_close_delay == 0u) {
            /* About to close / closing on simple rule — if still open, min-on. */
            st->valve_why = CTRL_VW_CLIMATE_OPEN;
        } else {
            st->valve_why = CTRL_VW_CLIMATE_OPEN;
        }
    } else if (close_req != 0u) {
        st->valve_why = CTRL_VW_CLOSE_THRESH;
    } else {
        st->valve_why = CTRL_VW_NO_DEMAND;
    }

    /* ---- status bits ---- */
    bits = 0u;
    if (st->valve_on != 0u) {
        bits = (unsigned char)(bits | CTRL_ST_VALVE_ON);
    }
    if (ovrd_active != 0u) {
        bits = (unsigned char)(bits | CTRL_ST_OVRD);
    }
    if (st->freeze_latched != 0u) {
        bits = (unsigned char)(bits | CTRL_ST_FREEZE);
    }
    if (st->climate_want != 0u) {
        bits = (unsigned char)(bits | CTRL_ST_CLIMATE_WANT);
    }
    if (st->fan_run != 0u) {
        bits = (unsigned char)(bits | CTRL_ST_FAN_RUN);
    }
    if (st->pid_hold_i != 0u) {
        bits = (unsigned char)(bits | CTRL_ST_PID_HOLD_I);
    }
    if (st->pid_hunt != 0u) {
        bits = (unsigned char)(bits | CTRL_ST_PID_HUNT);
        if (st->fan_why == CTRL_FW_RUN_PI) {
            st->fan_why = CTRL_FW_RUN_HUNT;
        }
    }
    if (force_close != 0u) {
        bits = (unsigned char)(bits | CTRL_ST_SAFETY);
    }
    st->status_bits = bits;
}

void ctrl_tick_1s(ctrl_state_t *st, const ctrl_in_t *in)
{
    unsigned char emode;
    unsigned char want;
    unsigned char force_close;

    emode = ctrl_effective_mode(in);
    /* Decide the Automatic satisfied state before the valve request. */
    update_fan_sp_want(st, in, emode);

    /* Override 30 min auto-clear (caller also clears ovrd_en in its copy). */
    if (in->ovrd_en != 0u) {
        if (st->ovrd_remain_s == 0u) {
            /* Fresh enable — start countdown. */
            st->ovrd_remain_s = CTRL_OVRD_TIMEOUT_S;
        } else if (st->ovrd_remain_s > 0u) {
            st->ovrd_remain_s--;
        }
    } else {
        st->ovrd_remain_s = 0u;
    }

    /* Min on/off lock countdown; apply pending want when lock ends. */
    if (st->valve_lock_s > 0u) {
        st->valve_lock_s--;
        if (st->valve_lock_s == 0u && st->valve_want != st->valve_on) {
            st->valve_on = st->valve_want;
            if (st->valve_want != 0u) {
                st->valve_lock_s = in->min_on_s;
            } else {
                st->valve_lock_s = in->min_off_s;
            }
        }
    }

    update_coil_useful(st, in, emode);

    force_close = safety_force_close(st, in, emode);

    if (in->ovrd_en != 0u && st->ovrd_remain_s > 0u) {
        want = (in->ovrd_valve != 0u) ? 1u : 0u;
        st->climate_want = want;
    } else {
        want = climate_valve_want(st, in, emode);
        st->climate_want = want;
    }

    if (force_close != 0u) {
        want = 0u;
    }
    if (in->valve_fitted == 0u || in->on_off == 0u) {
        want = 0u;
    }

    valve_drive_locked(st, want, in->min_on_s, in->min_off_s);

    /* If override timed out this tick, force closed (caller clears 28501). */
    if (in->ovrd_en != 0u && st->ovrd_remain_s == 0u) {
        st->valve_lock_s = 0u;
        st->valve_want = 0u;
        if (force_close != 0u || climate_valve_want(st, in, emode) == 0u) {
            st->valve_on = 0u;
        }
    }

    /* Freeze, room fault, and a cooling or dehumidify coil fault close
       now, even if minimum-on is still counting. The close starts the
       full minimum-off time. A normal power-off already went through
       valve_drive_locked and still waits out minimum-on. */
    if (force_close != 0u) {
        st->valve_want = 0u;
        if (st->valve_on != 0u) {
            st->valve_on = 0u;
            st->valve_lock_s = in->min_off_s;
        }
    }

    update_fan_command(st, in, emode);
    ctrl_set_reasons(st, in, emode, force_close);

    if (st->pid_age_s < 65535u) {
        st->pid_age_s++;
    }
}

#define CTRL_STORE_MAX          1000000L /* 100.0000 % */
#define CTRL_KP_EFF_MAX         20000u   /* Kp 200.00 %/°F at use */
#define CTRL_ERR_USE_TF         100      /* +/- 10.0 °F at use */
#define CTRL_INTERVAL_MAX_S     60u

static unsigned int pid_interval_eff(const ctrl_in_t *in)
{
    unsigned int interval;

    interval = in->pid_interval_s;
    if (interval == 0u) {
        interval = 10u;
    }
    if (interval > CTRL_INTERVAL_MAX_S) {
        interval = CTRL_INTERVAL_MAX_S;
    }
    return interval;
}

static void pid_clear_store(ctrl_state_t *st)
{
    st->pid_integ_tenth = 0L;
    st->pid_i_tenth = 0;
}

static long pid_store_delta(unsigned int kp_eff, int err_tf,
                            unsigned int interval, unsigned int ti_s)
{
    long num;

    /* Cast before the first multiply. Division truncates toward zero. */
    num = (long)kp_eff * (long)err_tf;
    num = num * (long)interval;
    num = num * 10L;
    return num / (long)ti_s;
}

static long pid_clamp_store(long v)
{
    if (v < 0L) {
        return 0L;
    }
    if (v > CTRL_STORE_MAX) {
        return CTRL_STORE_MAX;
    }
    return v;
}

void ctrl_tick_pid(ctrl_state_t *st, const ctrl_in_t *in)
{
    unsigned char emode;
    int sp_tf;
    int err_tf;
    int err_use;
    int p_tenth;
    int i_tenth;
    int out_tenth;
    unsigned int interval;
    unsigned char hold_i;
    long delta;
    long p_long;

    interval = pid_interval_eff(in);
    emode = ctrl_effective_mode(in);

    if (in->on_off == 0u || in->fan != CTRL_FAN_AUTO
        || (emode != CTRL_MODE_COOL && emode != CTRL_MODE_HEAT)) {
        st->pid_err_tf = 0;
        st->pid_p_tenth = 0;
        pid_clear_store(st);
        st->pid_out_pct = 0u;
        st->pid_hold_i = 0u;
        st->pid_hunt = 0u;
        st->pid_mode = 0u;
        return;
    }

    /* A heat/cool change must not reuse the other mode's stored demand. */
    if ((st->pid_mode == CTRL_MODE_HEAT || st->pid_mode == CTRL_MODE_COOL)
        && st->pid_mode != emode) {
        pid_clear_store(st);
    }
    st->pid_mode = emode;

    /* While Automatic fan is satisfied, or waiting for the valve, keep
       stored demand and output at 0. */
    if (st->auto_sat != 0u
        || (in->fan == CTRL_FAN_AUTO
            && in->valve_fitted != 0u
            && st->valve_on == 0u
            && (emode == CTRL_MODE_HEAT || emode == CTRL_MODE_COOL))) {
        pid_clear_store(st);
        st->pid_p_tenth = 0;
        st->pid_out_pct = 0u;
        st->pid_hold_i = 0u;
        st->pid_err_tf = demand_tenths(in, emode);
        return;
    }

    /* Automatic fan stops at 1.0 °F past the setpoint. Clear the store then. */
    if (demand_tenths(in, emode) <= -CTRL_AUTO_HOLD_PAST_TF) {
        pid_clear_store(st);
    }

    /* Ti 0 means proportional only. Stored demand stays at 0. */
    if (in->ti_s == 0u) {
        pid_clear_store(st);
    }

    if (st->pid_age_s < interval) {
        return;
    }
    st->pid_age_s = 0u;

    sp_tf = setpoint_tf(in, emode);
    /* Spec 46907: setpoint − room, sign per mode.
       Cooling: positive error when room above SP (need more fan).
       Heating: positive when room below SP. */
    if (emode == CTRL_MODE_COOL) {
        err_tf = in->room_tf - sp_tf;
    } else {
        err_tf = sp_tf - in->room_tf;
    }
    /* Signed error: positive means the room still needs conditioning.
       Negative means the room has gone past the setpoint. */
    st->pid_err_tf = err_tf;

    /* Optional gain scheduling (28415): while valve open, scale Kp by
       ref_ΔT / (coil − room) in whole °F, clamped 0.5×..2.0×.
       Off when gain_ref_f = 0 or coil not warmer than room. */
    {
        unsigned int kp_eff;
        unsigned long kp_long;
        long scale_x1000;
        int dt_f;

        kp_long = (unsigned long)in->kp_x100;
        if (st->valve_on != 0u && in->gain_ref_f != 0u) {
            dt_f = (in->coil_tf - in->room_tf) / 10;
            if (dt_f > 0) {
                scale_x1000 = ((long)in->gain_ref_f * 1000L) / (long)dt_f;
                if (scale_x1000 < 500L) {
                    scale_x1000 = 500L;
                }
                if (scale_x1000 > 2000L) {
                    scale_x1000 = 2000L;
                }
                /* Keep the scheduled gain in 32 bits until after the use cap. */
                kp_long = ((unsigned long)in->kp_x100 * (unsigned long)scale_x1000)
                          / 1000ul;
            }
        }
        if (kp_long > (unsigned long)CTRL_KP_EFF_MAX) {
            kp_long = (unsigned long)CTRL_KP_EFF_MAX;
        }
        kp_eff = (unsigned int)kp_long;

        err_use = err_tf;
        if (err_use > CTRL_ERR_USE_TF) {
            err_use = CTRL_ERR_USE_TF;
        }
        if (err_use < -CTRL_ERR_USE_TF) {
            err_use = -CTRL_ERR_USE_TF;
        }

        /* P: Kp is % fan per °F (register × 0.01). err in tenths °F.
           tenth-% = kp_eff * err_tf / 100. The multiply is 32-bit.
           After the use caps, the result fits in a signed 16-bit int. */
        p_long = ((long)kp_eff * (long)err_use) / 100L;
        if (p_long > 32767L) {
            p_long = 32767L;
        }
        if (p_long < -32768L) {
            p_long = -32768L;
        }
        p_tenth = (int)p_long;
        st->pid_p_tenth = p_tenth;

        hold_i = 0u;
        if (in->ti_s == 0u) {
            pid_clear_store(st);
        } else {
            delta = pid_store_delta(kp_eff, err_use, interval, in->ti_s);
            if (delta > 0L) {
                if (st->valve_on == 0u) {
                    hold_i = 1u;
                }
                if ((st->blocked & (CTRL_BLK_COIL | CTRL_BLK_FAULT | CTRL_BLK_FREEZE
                                    | CTRL_BLK_VALVE | CTRL_BLK_COMFORT)) != 0u) {
                    hold_i = 1u;
                }
                /* Hold a further increase when total demand is already 100%.
                   A negative error must still reduce stored demand. */
                if (st->pid_out_pct >= 100u) {
                    hold_i = 1u;
                }
            }
            if (hold_i == 0u) {
                st->pid_integ_tenth = pid_clamp_store(st->pid_integ_tenth + delta);
            }
        }
        st->pid_hold_i = hold_i;
        /* 1 count = 0.0001 %. 46909 stays in tenths of a percent. */
        i_tenth = (int)(st->pid_integ_tenth / 1000L);
        st->pid_i_tenth = i_tenth;
    }

    out_tenth = p_tenth + i_tenth;
    out_tenth = iclamp(out_tenth, 0, 1000); /* 0..100.0 % */
    st->pid_out_pct = (unsigned int)(out_tenth / 10);

    /* Hunt / saturated: large demand while output pegged high, or err sign flips. */
    {
        signed char sgn;
        sgn = 0;
        if (err_tf > 0) {
            sgn = 1;
        } else if (err_tf < 0) {
            sgn = -1;
        }
        /* Small swings around the setpoint are normal holding.
           Count a hunt only when the room is still well off the setpoint. */
        if (st->prev_err_sign != 0 && sgn != 0 && sgn != st->prev_err_sign
            && (err_tf > (int)in->open_thresh_tf
                || err_tf < -((int)in->open_thresh_tf))) {
            if (st->err_flip_count < 255u) {
                st->err_flip_count++;
            }
        }
        if (sgn != 0) {
            st->prev_err_sign = sgn;
        }
        st->pid_hunt = 0u;
        if (st->valve_on != 0u && hold_i == 0u) {
            if (st->pid_out_pct >= 90u
                && err_tf > (int)(in->open_thresh_tf * 4u)) {
                st->pid_hunt = 1u; /* saturated, still losing */
            }
            if (st->err_flip_count >= 3u) {
                st->pid_hunt = 1u;
            }
        }
        if (st->pid_hunt == 0u && st->err_flip_count > 0u
            && err_tf > -(int)in->open_thresh_tf
            && err_tf < (int)in->open_thresh_tf) {
            st->err_flip_count = 0u; /* settled — clear flip streak */
        }
    }

    (void)iabs;
    (void)uclamp;
}
