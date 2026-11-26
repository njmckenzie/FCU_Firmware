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
    in->open_thresh_tf = 5u;    /* 0.5 °F */
    in->close_thresh_tf = 3u;   /* 0.3 °F */
    in->close_delay_s = 300u;
    in->min_on_s = 300u;
    in->min_off_s = 300u;
    in->fan_min_rpm = 500u;
    in->fan_max_rpm = 1600u;
    in->custom_rpm = 1000u;
    in->fan_meas_rpm = 0u;
    in->kp_x100 = 200u;         /* 2.00 % fan per °F — starting guess */
    in->ti_s = 120u;
    in->td_s = 0u;
    in->pid_interval_s = 10u;
    in->coil_on_f = 10u;
    in->coil_off_f = 5u;
    in->fan_min_run_s = 120u;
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
    st->pid_integ_tenth = 0;
    st->pid_out_pct = 0u;
    st->pid_age_s = 0u;
    st->climate_want = 0u;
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
    if (emode == CTRL_MODE_FAN || emode == CTRL_MODE_DEHUM) {
        /* Dehumidify needs DHT22 (step 7) — keep valve closed for now. */
        return 0u;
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

/* Safety may force the valve closed even during override. */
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
    } else {
        /* Fan-only / dehum stub: allow fan. */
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
            if (st->fan_run_s >= in->fan_min_run_s) {
                want = 0u;
            }
        }
        st->fan_allowed = want;
    }
}

static void update_fan_command(ctrl_state_t *st, const ctrl_in_t *in,
                               unsigned char emode)
{
    unsigned char blk;
    unsigned int target;
    unsigned char run;

    blk = 0u;
    run = 0u;
    target = 0u;

    if (in->on_off == 0u) {
        st->blocked = CTRL_BLK_FAULT; /* treat off as idle; no run */
        st->fan_target_rpm = 0u;
        st->fan_run = 0u;
        st->at_min_s = 0u;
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
    if (st->valve_on == 0u && emode == CTRL_MODE_HEAT) {
        /* Heating: fan stops when valve closed (once coil not useful). */
        if (st->fan_allowed == 0u) {
            blk = (unsigned char)(blk | CTRL_BLK_VALVE);
        }
    }
    if (st->valve_on == 0u && emode == CTRL_MODE_DEHUM) {
        blk = (unsigned char)(blk | CTRL_BLK_VALVE);
    }
    /* Cooling: when valve closes, keep fan at minimum (spec). */
    if (st->valve_on == 0u && emode == CTRL_MODE_COOL
        && (blk & CTRL_BLK_FAULT) == 0u
        && (blk & CTRL_BLK_COIL) == 0u) {
        blk = (unsigned char)(blk | CTRL_BLK_VALVE);
    }

    if ((blk & (CTRL_BLK_FAULT | CTRL_BLK_COIL | CTRL_BLK_VALVE)) != 0u) {
        if (emode == CTRL_MODE_COOL && (blk & CTRL_BLK_VALVE) != 0u
            && (blk & CTRL_BLK_FAULT) == 0u
            && (blk & CTRL_BLK_COIL) == 0u) {
            run = 1u;
            target = in->fan_min_rpm;
        } else if (emode == CTRL_MODE_COOL && (blk & CTRL_BLK_COIL) != 0u
                   && st->fan_run_s > 0u
                   && st->fan_run_s < in->fan_min_run_s) {
            /* Min-run hold while usefulness drops. */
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
            /* Map PID 0..100 % → min..max rpm. */
            target = in->fan_min_rpm
                + (unsigned int)(((unsigned long)(in->fan_max_rpm - in->fan_min_rpm)
                                  * (unsigned long)st->pid_out_pct) / 100ul);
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

    st->blocked = blk;
    st->fan_target_rpm = target;
    st->fan_run = run;
}

void ctrl_tick_1s(ctrl_state_t *st, const ctrl_in_t *in)
{
    unsigned char emode;
    unsigned char want;
    unsigned char force_close;

    emode = ctrl_effective_mode(in);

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

    update_fan_command(st, in, emode);

    if (st->pid_age_s < 65535u) {
        st->pid_age_s++;
    }
}

void ctrl_tick_pid(ctrl_state_t *st, const ctrl_in_t *in)
{
    unsigned char emode;
    int sp_tf;
    int err_tf;
    int p_tenth;
    int i_tenth;
    int out_tenth;
    unsigned int interval;
    unsigned char hold_i;

    interval = in->pid_interval_s;
    if (interval == 0u) {
        interval = 10u;
    }
    if (st->pid_age_s < interval) {
        return;
    }
    st->pid_age_s = 0u;

    emode = ctrl_effective_mode(in);
    if (in->on_off == 0u || in->fan != CTRL_FAN_AUTO
        || (emode != CTRL_MODE_COOL && emode != CTRL_MODE_HEAT)) {
        st->pid_err_tf = 0;
        st->pid_p_tenth = 0;
        st->pid_i_tenth = 0;
        st->pid_out_pct = 0u;
        return;
    }

    sp_tf = setpoint_tf(in, emode);
    /* Spec 46907: setpoint − room, sign per mode.
       Cooling: positive error when room above SP (need more fan).
       Heating: positive when room below SP. */
    if (emode == CTRL_MODE_COOL) {
        err_tf = in->room_tf - sp_tf;
    } else {
        err_tf = sp_tf - in->room_tf;
    }
    if (err_tf < 0) {
        err_tf = 0; /* only drive when past setpoint the demand way */
    }
    st->pid_err_tf = err_tf;

    /* P: Kp is % fan per °F (register × 0.01). err in tenths °F.
       p_tenth = Kp_x100 * err_tf / 100   → tenths of % per (err in °F*10)/10
       % = (kp_x100 * 0.01) * (err_tf / 10)
       tenth-% = 10 * % = kp_x100 * err_tf / 100 */
    p_tenth = (int)(((long)in->kp_x100 * (long)err_tf) / 100L);
    st->pid_p_tenth = p_tenth;

    hold_i = 0u;
    if (st->valve_on == 0u) {
        hold_i = 1u;
    }
    if ((st->blocked & (CTRL_BLK_COIL | CTRL_BLK_FAULT | CTRL_BLK_FREEZE
                        | CTRL_BLK_VALVE)) != 0u) {
        hold_i = 1u;
    }

    if (hold_i == 0u && in->ti_s > 0u) {
        /* Integrate: add (err_°F / Ti) * dt * 10 for tenths-% .
           dI_tenth ≈ kp? Standard PI: I += err * (dt/Ti) * Kp scale.
           Simple: integ += err_tf * interval / ti_s  (tenths-°F·s / s)
           then i_tenth = integ * kp_x100 / 1000  — keep modest. */
        st->pid_integ_tenth += (int)(((long)err_tf * (long)interval)
                                     / (long)in->ti_s);
        st->pid_integ_tenth = iclamp(st->pid_integ_tenth, 0, 10000);
    }
    /* Convert integrator (tenths-°F accumulated) with Kp scale → tenths %. */
    i_tenth = (int)(((long)st->pid_integ_tenth * (long)in->kp_x100) / 1000L);
    st->pid_i_tenth = i_tenth;

    out_tenth = p_tenth + i_tenth;
    out_tenth = iclamp(out_tenth, 0, 1000); /* 0..100.0 % */
    st->pid_out_pct = (unsigned int)(out_tenth / 10);

    (void)iabs; /* silence if unused on some builds */
    (void)uclamp;
}
