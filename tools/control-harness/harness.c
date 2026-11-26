/* PC test harness for firmware/control — gcc host, no MCU.
 *
 * Unit tests + short scenario CSVs. Run: make && ./build/harness
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

#include "control.h"

static int g_fail;

static void expect_eq_u(const char *name, unsigned int got, unsigned int want)
{
    if (got != want) {
        fprintf(stderr, "FAIL %s: got %u want %u\n", name, got, want);
        g_fail++;
    }
}

static void expect_eq_c(const char *name, unsigned char got, unsigned char want)
{
    expect_eq_u(name, (unsigned int)got, (unsigned int)want);
}

static void tick_n(ctrl_state_t *st, ctrl_in_t *in, unsigned int n)
{
    unsigned int i;
    for (i = 0u; i < n; i++) {
        ctrl_tick_1s(st, in);
        ctrl_tick_pid(st, in);
        /* Mirror firmware: clear override when countdown hits 0. */
        if (in->ovrd_en != 0u && st->ovrd_remain_s == 0u) {
            in->ovrd_en = 0u;
        }
        in->fan_meas_rpm = st->fan_run ? st->fan_target_rpm : 0u;
    }
}

/* ---- unit tests ---- */

static void test_cool_open_close(void)
{
    ctrl_in_t in;
    ctrl_state_t st;

    ctrl_in_defaults(&in);
    ctrl_init(&st);
    in.min_on_s = 0u;
    in.min_off_s = 0u;
    in.close_delay_s = 0u;
    in.fan = CTRL_FAN_LOW; /* simple on/off valve rule */
    in.mode = CTRL_MODE_COOL;
    in.cool_sp_f = 72u;
    in.room_tf = 720; /* at SP — closed */
    in.coil_tf = 450;
    tick_n(&st, &in, 2u);
    expect_eq_c("cool@SP valve", st.valve_on, 0u);

    in.room_tf = 726; /* +0.6 °F ≥ 0.5 open */
    tick_n(&st, &in, 2u);
    expect_eq_c("cool open", st.valve_on, 1u);

    in.room_tf = 716; /* 0.4 °F below SP ≥ 0.3 close */
    tick_n(&st, &in, 2u);
    expect_eq_c("cool close", st.valve_on, 0u);
}

static void test_heat_open_close(void)
{
    ctrl_in_t in;
    ctrl_state_t st;

    ctrl_in_defaults(&in);
    ctrl_init(&st);
    in.min_on_s = 0u;
    in.min_off_s = 0u;
    in.close_delay_s = 0u;
    in.fan = CTRL_FAN_LOW;
    in.mode = CTRL_MODE_HEAT;
    in.heat_sp_f = 70u;
    in.room_tf = 700;
    in.coil_tf = 900; /* useful coil */
    tick_n(&st, &in, 2u);
    expect_eq_c("heat@SP valve", st.valve_on, 0u);

    in.room_tf = 694; /* 0.6 below → open */
    tick_n(&st, &in, 2u);
    expect_eq_c("heat open", st.valve_on, 1u);

    in.room_tf = 704; /* 0.4 above → close */
    tick_n(&st, &in, 2u);
    expect_eq_c("heat close", st.valve_on, 0u);
}

static void test_min_on_lock(void)
{
    ctrl_in_t in;
    ctrl_state_t st;

    ctrl_in_defaults(&in);
    ctrl_init(&st);
    in.min_on_s = 5u;
    in.min_off_s = 0u;
    in.close_delay_s = 0u;
    in.fan = CTRL_FAN_LOW;
    in.mode = CTRL_MODE_COOL;
    in.cool_sp_f = 72u;
    in.coil_tf = 450;
    in.room_tf = 730;
    tick_n(&st, &in, 1u);
    expect_eq_c("min-on open", st.valve_on, 1u);
    expect_eq_u("min-on lock", st.valve_lock_s, 5u); /* set this tick; countdown next */

    in.room_tf = 700; /* demand close while locked */
    tick_n(&st, &in, 2u);
    expect_eq_c("min-on held", st.valve_on, 1u);

    tick_n(&st, &in, 5u);
    expect_eq_c("min-on released", st.valve_on, 0u);
}

static void test_freeze_guard(void)
{
    ctrl_in_t in;
    ctrl_state_t st;

    ctrl_in_defaults(&in);
    ctrl_init(&st);
    in.min_on_s = 0u;
    in.min_off_s = 0u;
    in.close_delay_s = 0u;
    in.fan = CTRL_FAN_LOW;
    in.mode = CTRL_MODE_COOL;
    in.cool_sp_f = 72u;
    in.room_tf = 730;
    in.coil_tf = 450;
    tick_n(&st, &in, 1u);
    expect_eq_c("pre-freeze open", st.valve_on, 1u);

    in.coil_tf = 350; /* 35 °F */
    tick_n(&st, &in, 1u);
    expect_eq_c("freeze close", st.valve_on, 0u);
    expect_eq_c("freeze latch", st.freeze_latched, 1u);

    in.coil_tf = 390; /* still below 41 */
    tick_n(&st, &in, 1u);
    expect_eq_c("freeze hold", st.valve_on, 0u);

    in.coil_tf = 420; /* 42 °F */
    tick_n(&st, &in, 1u);
    expect_eq_c("freeze clear open", st.valve_on, 1u);
    expect_eq_c("freeze clear", st.freeze_latched, 0u);
}

static void test_coil_fault_cooling(void)
{
    ctrl_in_t in;
    ctrl_state_t st;

    ctrl_in_defaults(&in);
    ctrl_init(&st);
    in.min_on_s = 0u;
    in.min_off_s = 0u;
    in.fan = CTRL_FAN_LOW;
    in.mode = CTRL_MODE_COOL;
    in.room_tf = 730;
    in.coil_tf = 450;
    tick_n(&st, &in, 1u);
    expect_eq_c("fault pre open", st.valve_on, 1u);

    in.fault_coil = 1u;
    tick_n(&st, &in, 1u);
    expect_eq_c("coil fault close", st.valve_on, 0u);
}

static void test_override_vs_freeze(void)
{
    ctrl_in_t in;
    ctrl_state_t st;

    ctrl_in_defaults(&in);
    ctrl_init(&st);
    in.min_on_s = 0u;
    in.min_off_s = 0u;
    in.mode = CTRL_MODE_COOL;
    in.fan = CTRL_FAN_LOW;
    in.room_tf = 700; /* no climate demand */
    in.coil_tf = 450;
    in.ovrd_en = 1u;
    in.ovrd_valve = 1u;
    tick_n(&st, &in, 1u);
    expect_eq_c("ovrd open", st.valve_on, 1u);

    in.coil_tf = 340;
    tick_n(&st, &in, 1u);
    expect_eq_c("ovrd freeze wins", st.valve_on, 0u);
}

static void test_fan_only_no_valve(void)
{
    ctrl_in_t in;
    ctrl_state_t st;

    ctrl_in_defaults(&in);
    ctrl_init(&st);
    in.min_on_s = 0u;
    in.mode = CTRL_MODE_FAN;
    in.fan = CTRL_FAN_MED;
    in.room_tf = 800;
    tick_n(&st, &in, 3u);
    expect_eq_c("fan-only valve", st.valve_on, 0u);
}

static void test_override_timeout_armed(void)
{
    ctrl_in_t in;
    ctrl_state_t st;

    ctrl_in_defaults(&in);
    ctrl_init(&st);
    in.min_on_s = 0u;
    in.ovrd_en = 1u;
    in.ovrd_valve = 1u;
    in.mode = CTRL_MODE_FAN;
    in.coil_tf = 500;
    tick_n(&st, &in, 1u);
    expect_eq_u("ovrd countdown started", st.ovrd_remain_s > 1700u ? 1u : 0u, 1u);
    expect_eq_c("ovrd valve on", st.valve_on, 1u);
}

static void test_why_codes(void)
{
    ctrl_in_t in;
    ctrl_state_t st;

    ctrl_in_defaults(&in);
    ctrl_init(&st);
    in.min_on_s = 0u;
    in.min_off_s = 0u;
    in.close_delay_s = 0u;
    in.fan = CTRL_FAN_LOW;
    in.mode = CTRL_MODE_COOL;
    in.cool_sp_f = 72u;
    in.coil_tf = 450;
    in.room_tf = 720;
    tick_n(&st, &in, 2u);
    expect_eq_c("why no demand", st.valve_why, CTRL_VW_NO_DEMAND);

    in.room_tf = 730;
    tick_n(&st, &in, 2u);
    expect_eq_c("why climate open", st.valve_why, CTRL_VW_CLIMATE_OPEN);
    expect_eq_u("status valve bit",
                (unsigned int)(st.status_bits & CTRL_ST_VALVE_ON), 1u);

    in.coil_tf = 340;
    tick_n(&st, &in, 1u);
    expect_eq_c("why freeze", st.valve_why, CTRL_VW_FREEZE);

    in.coil_tf = 450;
    in.ovrd_en = 1u;
    in.ovrd_valve = 1u;
    in.room_tf = 700;
    tick_n(&st, &in, 1u);
    expect_eq_c("why ovrd open", st.valve_why, CTRL_VW_OVRD_OPEN);
}

static void run_unit_tests(void)
{
    printf("Unit tests...\n");
    test_cool_open_close();
    test_heat_open_close();
    test_min_on_lock();
    test_freeze_guard();
    test_coil_fault_cooling();
    test_override_vs_freeze();
    test_fan_only_no_valve();
    test_override_timeout_armed();
    test_why_codes();
    if (g_fail == 0) {
        printf("  all unit tests passed\n");
    } else {
        printf("  %d failure(s)\n", g_fail);
    }
}

/* ---- simple room sim + scenarios ---- */

typedef struct {
    double room_f;
    double coil_f;
    double outdoor_f;
    double supply_f;     /* water temp when valve open */
    unsigned char stuck_valve; /* 1 = ignore commanded valve */
    unsigned char stuck_open;
    unsigned char unplug_coil;
} sim_t;

static void sim_step(sim_t *sim, const ctrl_state_t *st, double dt_s)
{
    double valve;
    double fan_frac;
    double q_coil;
    double loss;

    valve = (st->valve_on != 0u) ? 1.0 : 0.0;
    if (sim->stuck_valve != 0u) {
        valve = (sim->stuck_open != 0u) ? 1.0 : 0.0;
    }
    /* Wax lag: coil drifts toward supply or room. */
    {
        double target = (valve > 0.5) ? sim->supply_f : sim->room_f;
        sim->coil_f += (target - sim->coil_f) * (1.0 - (0.92 * dt_s / 60.0));
    }
    fan_frac = (st->fan_target_rpm > 0u)
        ? ((double)st->fan_target_rpm / 1600.0) : 0.0;
    if (fan_frac > 1.0) {
        fan_frac = 1.0;
    }
    q_coil = fan_frac * (sim->coil_f - sim->room_f) * 0.02 * dt_s;
    loss = (sim->outdoor_f - sim->room_f) * 0.0015 * dt_s;
    sim->room_f += q_coil + loss;
}

static void write_scenario(const char *name, void (*setup)(ctrl_in_t *, sim_t *),
                           unsigned int seconds)
{
    char path[256];
    FILE *fp;
    ctrl_in_t in;
    ctrl_state_t st;
    sim_t sim;
    unsigned int t;
    unsigned int step = 10u;

    snprintf(path, sizeof(path), "build/scenarios/%s.csv", name);
    fp = fopen(path, "w");
    if (fp == NULL) {
        perror(path);
        g_fail++;
        return;
    }
    fprintf(fp, "t_s,room_f,coil_f,valve,fan_rpm,pid_pct,blocked,freeze\n");

    ctrl_in_defaults(&in);
    ctrl_init(&st);
    memset(&sim, 0, sizeof(sim));
    sim.room_f = 72.0;
    sim.coil_f = 72.0;
    sim.outdoor_f = 55.0;
    sim.supply_f = 45.0;
    setup(&in, &sim);

    for (t = 0u; t <= seconds; t += step) {
        in.room_tf = (int)(sim.room_f * 10.0 + 0.5);
        if (sim.unplug_coil != 0u) {
            in.fault_coil = 1u;
            in.coil_tf = 0;
        } else {
            in.coil_tf = (int)(sim.coil_f * 10.0 + 0.5);
        }
        in.fan_meas_rpm = st.fan_run ? st.fan_target_rpm : 0u;

        fprintf(fp, "%u,%.2f,%.2f,%u,%u,%u,%u,%u\n",
                t, sim.room_f, sim.coil_f,
                (unsigned)st.valve_on, st.fan_target_rpm, st.pid_out_pct,
                (unsigned)st.blocked, (unsigned)st.freeze_latched);

        {
            unsigned int i;
            for (i = 0u; i < step; i++) {
                ctrl_tick_1s(&st, &in);
                ctrl_tick_pid(&st, &in);
                if (in.ovrd_en != 0u && st.ovrd_remain_s == 0u) {
                    in.ovrd_en = 0u;
                }
                sim_step(&sim, &st, 1.0);
                in.room_tf = (int)(sim.room_f * 10.0 + 0.5);
                if (sim.unplug_coil == 0u) {
                    in.coil_tf = (int)(sim.coil_f * 10.0 + 0.5);
                }
                in.fan_meas_rpm = st.fan_run ? st.fan_target_rpm : 0u;
            }
        }
    }
    fclose(fp);
    printf("  wrote %s\n", path);
}

static void setup_cold_morning(ctrl_in_t *in, sim_t *sim)
{
    in->mode = CTRL_MODE_HEAT;
    in->fan = CTRL_FAN_AUTO;
    in->heat_sp_f = 70u;
    in->min_on_s = 60u;
    in->min_off_s = 60u;
    in->close_delay_s = 60u;
    sim->room_f = 58.0;
    sim->coil_f = 58.0;
    sim->outdoor_f = 35.0;
    sim->supply_f = 110.0;
}

static void setup_mild_cool(ctrl_in_t *in, sim_t *sim)
{
    in->mode = CTRL_MODE_COOL;
    in->fan = CTRL_FAN_AUTO;
    in->cool_sp_f = 74u;
    in->min_on_s = 60u;
    in->min_off_s = 60u;
    in->close_delay_s = 60u;
    sim->room_f = 78.0;
    sim->coil_f = 78.0;
    sim->outdoor_f = 82.0;
    sim->supply_f = 48.0;
}

static void setup_setpoint_step(ctrl_in_t *in, sim_t *sim)
{
    in->mode = CTRL_MODE_COOL;
    in->fan = CTRL_FAN_AUTO;
    in->cool_sp_f = 75u; /* will step in scenario via room only; SP drop simulated by lower SP */
    in->cool_sp_f = 72u; /* 3 °F lower demand */
    in->min_on_s = 30u;
    in->min_off_s = 30u;
    in->close_delay_s = 30u;
    sim->room_f = 75.0;
    sim->coil_f = 55.0;
    sim->outdoor_f = 80.0;
    sim->supply_f = 45.0;
}

static void setup_stuck_valve(ctrl_in_t *in, sim_t *sim)
{
    in->mode = CTRL_MODE_COOL;
    in->fan = CTRL_FAN_LOW;
    in->cool_sp_f = 72u;
    in->min_on_s = 0u;
    in->min_off_s = 0u;
    sim->room_f = 76.0;
    sim->coil_f = 50.0;
    sim->outdoor_f = 85.0;
    sim->supply_f = 45.0;
    sim->stuck_valve = 1u;
    sim->stuck_open = 0u; /* stuck closed — room won't cool */
}

static void setup_unplugged_coil(ctrl_in_t *in, sim_t *sim)
{
    in->mode = CTRL_MODE_COOL;
    in->fan = CTRL_FAN_LOW;
    in->cool_sp_f = 72u;
    in->min_on_s = 0u;
    sim->room_f = 78.0;
    sim->unplug_coil = 1u;
}

static void setup_near_freeze(ctrl_in_t *in, sim_t *sim)
{
    in->mode = CTRL_MODE_COOL;
    in->fan = CTRL_FAN_LOW;
    in->cool_sp_f = 72u;
    in->min_on_s = 0u;
    in->min_off_s = 0u;
    sim->room_f = 78.0;
    sim->coil_f = 38.0;
    sim->outdoor_f = 85.0;
    sim->supply_f = 34.0; /* will drift toward freeze */
}

static void run_scenarios(void)
{
    printf("Scenarios...\n");
#ifdef _WIN32
    _mkdir("build");
    _mkdir("build/scenarios");
#else
    mkdir("build", 0755);
    mkdir("build/scenarios", 0755);
#endif
    write_scenario("cold_morning", setup_cold_morning, 1800u);
    write_scenario("mild_cool", setup_mild_cool, 1800u);
    write_scenario("setpoint_step", setup_setpoint_step, 900u);
    write_scenario("stuck_valve", setup_stuck_valve, 600u);
    write_scenario("unplugged_coil", setup_unplugged_coil, 300u);
    write_scenario("near_freeze", setup_near_freeze, 600u);
}

int main(void)
{
    g_fail = 0;
    run_unit_tests();
    run_scenarios();
    if (g_fail != 0) {
        fprintf(stderr, "\nHarness finished with %d failure(s)\n", g_fail);
        return 1;
    }
    printf("\nHarness OK\n");
    return 0;
}
