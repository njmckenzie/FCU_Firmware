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
#include "dht22.h"

static int g_fail;

static void expect_near_i(const char *name, int got, int want, int tol)
{
    int d;
    d = got - want;
    if (d < 0) {
        d = -d;
    }
    if (d > tol) {
        fprintf(stderr, "FAIL %s: got %d want %d ±%d\n", name, got, want, tol);
        g_fail++;
    }
}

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

static void expect_eq_l(const char *name, long got, long want)
{
    if (got != want) {
        fprintf(stderr, "FAIL %s: got %ld want %ld\n", name, got, want);
        g_fail++;
    }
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
    expect_eq_c("cool@SP fan off", st.fan_run, 0u);
    expect_eq_c("cool@SP fan why", st.fan_why, CTRL_FW_OFF_SP);

    in.room_tf = 726; /* +0.6 °F ≥ 0.5 open */
    tick_n(&st, &in, 2u);
    expect_eq_c("cool open", st.valve_on, 1u);
    expect_eq_c("cool open fan", st.fan_run, 1u);

    in.room_tf = 716; /* 0.4 °F below SP ≥ 0.3 close */
    tick_n(&st, &in, 2u);
    expect_eq_c("cool close", st.valve_on, 0u);
    expect_eq_c("cool close fan off", st.fan_run, 0u);
    expect_eq_u("cool close fan rpm", st.fan_target_rpm, 0u);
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
    expect_eq_c("heat@SP fan off", st.fan_run, 0u);

    in.room_tf = 694; /* 0.6 below → open */
    tick_n(&st, &in, 2u);
    expect_eq_c("heat open", st.valve_on, 1u);
    expect_eq_c("heat open fan", st.fan_run, 1u);

    in.room_tf = 704; /* 0.4 above → close */
    tick_n(&st, &in, 2u);
    expect_eq_c("heat close", st.valve_on, 0u);
    expect_eq_c("heat close fan off", st.fan_run, 0u);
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
    expect_eq_c("coil fault fan off", st.fan_run, 0u);
}

static void test_room_fault_safe(void)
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
    expect_eq_c("room fault pre open", st.valve_on, 1u);
    expect_eq_c("room fault pre fan", st.fan_run, 1u);

    in.fault_room = 1u;
    tick_n(&st, &in, 1u);
    expect_eq_c("room fault close", st.valve_on, 0u);
    expect_eq_c("room fault fan off", st.fan_run, 0u);
    expect_eq_c("room fault why", st.valve_why, CTRL_VW_FAULT_ROOM);
}

/* Open the cooling valve and leave the minimum-on lock running. */
static void open_cool_min_on(ctrl_state_t *st, ctrl_in_t *in)
{
    ctrl_in_defaults(in);
    ctrl_init(st);
    in->min_on_s = 5u;
    in->min_off_s = 4u;
    in->close_delay_s = 0u;
    in->fan = CTRL_FAN_LOW;
    in->mode = CTRL_MODE_COOL;
    in->cool_sp_f = 72u;
    in->room_tf = 730;
    in->coil_tf = 450;
    tick_n(st, in, 1u);
    expect_eq_c("safety min-on open", st->valve_on, 1u);
    expect_eq_u("safety min-on lock", st->valve_lock_s, 5u);
}

static void test_freeze_during_min_on(void)
{
    ctrl_in_t in;
    ctrl_state_t st;

    open_cool_min_on(&st, &in);
    in.coil_tf = 350; /* 35.0 °F, freeze close */
    tick_n(&st, &in, 1u);
    expect_eq_c("freeze min-on close", st.valve_on, 0u);
    expect_eq_c("freeze min-on latch", st.freeze_latched, 1u);
    expect_eq_u("freeze min-off start", st.valve_lock_s, 4u);
    expect_eq_c("freeze min-on why", st.valve_why, CTRL_VW_FREEZE);

    /* Freeze clears while minimum-off is still running. Demand wants open. */
    in.coil_tf = 450;
    tick_n(&st, &in, 1u);
    expect_eq_c("freeze min-off hold", st.valve_on, 0u);
    expect_eq_c("freeze min-off clear", st.freeze_latched, 0u);
}

static void test_room_fault_during_min_on(void)
{
    ctrl_in_t in;
    ctrl_state_t st;

    open_cool_min_on(&st, &in);
    in.fault_room = 1u;
    tick_n(&st, &in, 1u);
    expect_eq_c("room fault min-on close", st.valve_on, 0u);
    expect_eq_u("room fault min-off start", st.valve_lock_s, 4u);
    expect_eq_c("room fault min-on why", st.valve_why, CTRL_VW_FAULT_ROOM);
}

static void test_coil_fault_during_min_on(void)
{
    ctrl_in_t in;
    ctrl_state_t st;

    open_cool_min_on(&st, &in);
    in.fault_coil = 1u;
    tick_n(&st, &in, 1u);
    expect_eq_c("coil fault min-on close", st.valve_on, 0u);
    expect_eq_u("coil fault min-off start", st.valve_lock_s, 4u);
    expect_eq_c("coil fault min-on why", st.valve_why, CTRL_VW_FAULT_COIL);
}

static void test_dehum_coil_fault_during_min_on(void)
{
    ctrl_in_t in;
    ctrl_state_t st;

    ctrl_in_defaults(&in);
    ctrl_init(&st);
    in.min_on_s = 5u;
    in.min_off_s = 4u;
    in.mode = CTRL_MODE_DEHUM;
    in.fan = CTRL_FAN_AUTO;
    in.room_tf = 720;
    in.coil_tf = 500;
    in.humid_tgt = 50u;
    in.humid_band = 3u;
    in.humid_x10 = 560u;
    in.humid_valid = 1u;
    in.fault_dht = 0u;
    in.dew_tf = 550;
    in.dew_margin_tf = 20u;
    tick_n(&st, &in, 1u);
    expect_eq_c("dehum fault min-on open", st.valve_on, 1u);
    expect_eq_u("dehum fault min-on lock", st.valve_lock_s, 5u);

    in.fault_coil = 1u;
    tick_n(&st, &in, 1u);
    expect_eq_c("dehum coil fault min-on close", st.valve_on, 0u);
    expect_eq_u("dehum coil fault min-off start", st.valve_lock_s, 4u);
    expect_eq_c("dehum coil fault min-on why", st.valve_why, CTRL_VW_FAULT_COIL);
}

static void test_power_off_waits_min_on(void)
{
    ctrl_in_t in;
    ctrl_state_t st;

    open_cool_min_on(&st, &in);
    in.on_off = 0u;
    tick_n(&st, &in, 1u);
    expect_eq_c("power off min-on held", st.valve_on, 1u);

    tick_n(&st, &in, 5u);
    expect_eq_c("power off min-on released", st.valve_on, 0u);
}

static void check_room_select(const char *name,
                              unsigned char room_src,
                              unsigned char therm_ok, int therm_tf,
                              unsigned char dht_ok, int dht_tf,
                              int want_tf, unsigned char want_fault)
{
    int room_tf;
    unsigned char fault_room;

    room_tf = 0;
    fault_room = 9u;
    ctrl_select_room(room_src, therm_ok, therm_tf, dht_ok, dht_tf,
                     &room_tf, &fault_room);
    expect_near_i(name, room_tf, want_tf, 0);
    {
        char fault_name[80];
        snprintf(fault_name, sizeof(fault_name), "%s fault", name);
        expect_eq_c(fault_name, fault_room, want_fault);
    }
}

static void test_room_source_select(void)
{
    /* 28328 = 1 and DHT22 healthy: missing thermistor is not P4.
       Published room temperature follows the DHT22. */
    check_room_select("dht healthy, therm missing",
                      1u, 0u, 0, 1u, 715, 715, 0u);
    check_room_select("dht healthy, therm good",
                      1u, 1u, 720, 1u, 715, 715, 0u);

    /* 28328 = 1 and DHT22 faulted: fall back to a good thermistor.
       The source setting itself is not changed here. */
    check_room_select("dht fault, therm good",
                      1u, 1u, 720, 0u, 715, 720, 0u);

    /* 28328 = 1 and both sensors bad: P4. */
    check_room_select("dht fault, therm missing",
                      1u, 0u, 0, 0u, 715, 0, 1u);

    /* 28328 = 0: missing thermistor is still P4, even if DHT22 is healthy. */
    check_room_select("thermistor source, therm missing",
                      0u, 0u, 0, 1u, 715, 0, 1u);
    check_room_select("thermistor source, therm good",
                      0u, 1u, 720, 1u, 715, 720, 0u);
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
    expect_eq_c("fan-only runs", st.fan_run, 1u);
    expect_eq_u("fan-only rpm", st.fan_target_rpm, 1300u);
}

/* Cool: useful coil + valve closed + SP satisfied → fan 0 (not min). */
static void test_cool_sp_satisfied_fan_off(void)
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
    in.room_tf = 710; /* below SP — satisfied */
    in.coil_tf = 450; /* still useful (room−coil = 26 °F) */
    tick_n(&st, &in, 3u);
    expect_eq_c("cool sat valve", st.valve_on, 0u);
    expect_eq_c("cool sat fan", st.fan_run, 0u);
    expect_eq_u("cool sat rpm", st.fan_target_rpm, 0u);
    expect_eq_c("cool sat why", st.fan_why, CTRL_FW_OFF_SP);
}

/* Fixed fan in cool only while SP demand; stops on close side. */
static void test_cool_fixed_follows_sp(void)
{
    ctrl_in_t in;
    ctrl_state_t st;

    ctrl_in_defaults(&in);
    ctrl_init(&st);
    in.min_on_s = 0u;
    in.min_off_s = 0u;
    in.close_delay_s = 0u;
    in.fan = CTRL_FAN_HIGH;
    in.mode = CTRL_MODE_COOL;
    in.cool_sp_f = 72u;
    in.coil_tf = 450;
    in.room_tf = 730; /* demand */
    tick_n(&st, &in, 2u);
    expect_eq_c("cool fixed run", st.fan_run, 1u);
    expect_eq_u("cool fixed rpm", st.fan_target_rpm, 1600u);

    in.room_tf = 716; /* close side */
    tick_n(&st, &in, 2u);
    expect_eq_c("cool fixed stop", st.fan_run, 0u);
    expect_eq_u("cool fixed stop rpm", st.fan_target_rpm, 0u);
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

/* B22: override forces fan rpm even with no climate demand. */
static void test_override_fan_rpm(void)
{
    ctrl_in_t in;
    ctrl_state_t st;

    ctrl_in_defaults(&in);
    ctrl_init(&st);
    in.min_on_s = 0u;
    in.min_off_s = 0u;
    in.mode = CTRL_MODE_HEAT;
    in.fan = CTRL_FAN_AUTO;
    in.room_tf = 700; /* no heat demand vs 68 °F SP */
    in.coil_tf = 700; /* coil not useful for heat */
    in.ovrd_en = 1u;
    in.ovrd_valve = 1u;
    in.ovrd_fan_rpm = 1000u;
    tick_n(&st, &in, 1u);
    expect_eq_c("ovrd fan run", st.fan_run, 1u);
    expect_eq_u("ovrd fan rpm", st.fan_target_rpm, 1000u);
    expect_eq_c("ovrd fan why", st.fan_why, CTRL_FW_RUN_OVRD);
    expect_eq_c("ovrd valve still on", st.valve_on, 1u);

    in.ovrd_fan_rpm = 0u;
    tick_n(&st, &in, 1u);
    expect_eq_c("ovrd fan off", st.fan_run, 0u);
    expect_eq_u("ovrd fan zero", st.fan_target_rpm, 0u);

    /* Freeze still wins over forced fan. */
    in.ovrd_fan_rpm = 1000u;
    in.mode = CTRL_MODE_COOL;
    in.coil_tf = 340;
    tick_n(&st, &in, 1u);
    expect_eq_c("ovrd fan freeze off", st.fan_run, 0u);
    expect_eq_c("ovrd freeze valve", st.valve_on, 0u);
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

static void test_dht22_decode(void)
{
    unsigned char bytes[5];
    dht22_sample_t s;
    unsigned char bits[40];
    unsigned char i;

    /* 55.2 % RH, 24.6 °C → checksum */
    bytes[0] = 0x02;
    bytes[1] = 0x28; /* 552 */
    bytes[2] = 0x00;
    bytes[3] = 0xF6; /* 246 */
    bytes[4] = (unsigned char)((bytes[0] + bytes[1] + bytes[2] + bytes[3]) & 0xFFu);
    expect_eq_c("dht decode ok", dht22_decode(bytes, &s), DHT22_OK);
    expect_eq_u("dht humid", s.humid_x10, 552u);
    expect_eq_u("dht tc", (unsigned int)s.temp_tc_x10, 246u);
    /* 24.6 °C → 76.28 °F → 763 tenths */
    expect_near_i("dht tf", s.temp_tf, 763, 1);

    bytes[4] ^= 0xFFu;
    expect_eq_c("dht bad csum", dht22_decode(bytes, &s), DHT22_ERR_CHECKSUM);

    /* Negative temp: −10.1 °C, sign bit set, magnitude 101 */
    bytes[0] = 0x01;
    bytes[1] = 0x90; /* 400 = 40.0 % */
    bytes[2] = 0x80;
    bytes[3] = 0x65; /* 101 with sign */
    bytes[4] = (unsigned char)((bytes[0] + bytes[1] + bytes[2] + bytes[3]) & 0xFFu);
    expect_eq_c("dht neg ok", dht22_decode(bytes, &s), DHT22_OK);
    expect_eq_u("dht neg tc", (unsigned int)(-s.temp_tc_x10), 101u);

    for (i = 0u; i < 40u; i++) {
        bits[i] = 0u;
    }
    /* Encode humidity 0x012C = 300 (30.0 %) into first 16 bits */
    bits[7] = 1u; /* 0x01 */
    bits[10] = 1u;
    bits[11] = 1u; /* 0x2C = 0010 1100 → bits 8..15: 0,0,1,0,1,1,0,0 */
    bits[12] = 1u;
    bits[13] = 1u;
    /* Fix: 0x012C bit by bit MSB first */
    {
        unsigned int w = 0x012Cu;
        for (i = 0u; i < 16u; i++) {
            bits[i] = (unsigned char)((w >> (15u - i)) & 1u);
        }
        w = 0x00FAu; /* 250 = 25.0 °C */
        for (i = 0u; i < 16u; i++) {
            bits[(unsigned char)(16u + i)] =
                (unsigned char)((w >> (15u - i)) & 1u);
        }
    }
    dht22_bits_to_bytes(bits, bytes);
    bytes[4] = (unsigned char)((bytes[0] + bytes[1] + bytes[2] + bytes[3]) & 0xFFu);
    expect_eq_c("bits→bytes decode", dht22_decode(bytes, &s), DHT22_OK);
    expect_eq_u("bits humid", s.humid_x10, 300u);
    expect_eq_u("bits tc", (unsigned int)s.temp_tc_x10, 250u);
}

static void test_dewpoint(void)
{
    /* ~70 °F / 50 % → ~50.5 °F; allow ±1.5 °F */
    expect_near_i("dew 70F/50%", dht22_dewpoint_tf(700, 500u), 505, 15);
    expect_near_i("dew 75F/60%", dht22_dewpoint_tf(750, 600u), 602, 15);
    expect_near_i("dew 80F/40%", dht22_dewpoint_tf(800, 400u), 535, 20);
}

static void test_dehum_valve_fan(void)
{
    ctrl_in_t in;
    ctrl_state_t st;

    ctrl_in_defaults(&in);
    ctrl_init(&st);
    in.min_on_s = 0u;
    in.min_off_s = 0u;
    in.mode = CTRL_MODE_DEHUM;
    in.fan = CTRL_FAN_AUTO;
    in.room_tf = 720;          /* above 68 °F floor */
    in.coil_tf = 450;          /* cold coil */
    in.humid_tgt = 50u;
    in.humid_band = 3u;
    in.humid_x10 = 560u;       /* 56 % > 53 → open */
    in.humid_valid = 1u;
    in.fault_dht = 0u;
    in.dew_tf = 550;           /* 55.0 °F */
    in.dew_margin_tf = 20u;    /* need coil ≤ 53.0 °F */
    in.coil_tf = 500;          /* 50.0 — below dew−margin */
    tick_n(&st, &in, 2u);
    expect_eq_c("dehum valve open", st.valve_on, 1u);
    expect_eq_c("dehum fan run", st.fan_run, 1u);
    expect_eq_u("dehum fan min", st.fan_target_rpm, in.fan_min_rpm);
    expect_eq_c("dehum why open", st.valve_why, CTRL_VW_DEHUM_OPEN);

    /* Coil too warm vs dew → fan off, valve still open */
    in.coil_tf = 560;
    tick_n(&st, &in, 3u);
    expect_eq_c("dehum valve hold", st.valve_on, 1u);
    expect_eq_c("dehum fan dew block", st.fan_run, 0u);
    expect_eq_u("dehum dew flag",
                (unsigned int)(st.blocked & CTRL_BLK_DEW), CTRL_BLK_DEW);

    /* Humidity drops below target−band → close valve; fan off */
    in.humid_x10 = 450u; /* 45 % < 47 */
    in.coil_tf = 500;
    tick_n(&st, &in, 2u);
    expect_eq_c("dehum valve close", st.valve_on, 0u);
    expect_eq_c("dehum fan off dry", st.fan_run, 0u);

    /* Below temperature floor → valve closed */
    in.humid_x10 = 700u;
    in.room_tf = 660; /* 66 °F < 68 */
    tick_n(&st, &in, 2u);
    expect_eq_c("dehum floor close", st.valve_on, 0u);
    expect_eq_c("dehum why floor", st.valve_why, CTRL_VW_DEHUM_FLOOR);
}

static void test_dehum_dht_fault(void)
{
    ctrl_in_t in;
    ctrl_state_t st;

    ctrl_in_defaults(&in);
    ctrl_init(&st);
    in.min_on_s = 0u;
    in.min_off_s = 0u;
    in.mode = CTRL_MODE_DEHUM;
    in.room_tf = 720;
    in.coil_tf = 450;
    in.humid_x10 = 700u;
    in.humid_valid = 1u;
    in.dew_tf = 600;
    tick_n(&st, &in, 1u);
    expect_eq_c("dehum pre-fault open", st.valve_on, 1u);

    in.fault_dht = 1u;
    in.humid_valid = 0u;
    tick_n(&st, &in, 1u);
    expect_eq_c("dehum fault valve", st.valve_on, 0u);
    expect_eq_c("dehum fault why", st.valve_why, CTRL_VW_DEHUM_FAULT);
}

/* SA04: cool / Auto cool with hot coil must block fan (46911 bit1).
   Also covers heat→cool latch: hot coil useful for heat with no fan run
   must not leave fan_allowed set when Auto flips to cool. */
static void test_cool_hot_coil_blocks_fan(void)
{
    ctrl_in_t in;
    ctrl_state_t st;

    /* Direct Cool + hot coil from init. */
    ctrl_in_defaults(&in);
    ctrl_init(&st);
    in.min_on_s = 0u;
    in.min_off_s = 0u;
    in.close_delay_s = 0u;
    in.fan_min_run_s = 120u;
    in.mode = CTRL_MODE_COOL;
    in.fan = CTRL_FAN_AUTO;
    in.cool_sp_f = 78u;
    in.room_tf = 802; /* 80.2 °F — cool demand */
    in.coil_tf = 952; /* 95.2 °F — hot / wrong water */
    tick_n(&st, &in, 5u);
    expect_eq_c("cool hot coil fan off", st.fan_run, 0u);
    expect_eq_u("cool hot coil rpm", st.fan_target_rpm, 0u);
    expect_eq_u("cool hot coil blk1",
                (unsigned int)(st.blocked & CTRL_BLK_COIL),
                (unsigned int)CTRL_BLK_COIL);
    expect_eq_c("cool hot coil why", st.fan_why, CTRL_FW_OFF_COIL);

    /* Auto path matching bench SA04 after shoulder heat latch. */
    ctrl_in_defaults(&in);
    ctrl_init(&st);
    in.min_on_s = 0u;
    in.min_off_s = 0u;
    in.close_delay_s = 0u;
    in.fan_min_run_s = 120u;
    in.mode = CTRL_MODE_AUTO;
    in.fan = CTRL_FAN_AUTO;
    in.heat_sp_f = 68u;
    in.cool_sp_f = 78u;
    in.room_tf = 720; /* eff heat, no demand */
    in.coil_tf = 720;
    tick_n(&st, &in, 3u);
    expect_eq_c("sa04 stepA emode heat", st.eff_mode, CTRL_MODE_HEAT);

    in.coil_tf = 952; /* hot coil latches useful for heat; fan still off */
    tick_n(&st, &in, 3u);
    expect_eq_c("sa04 stepB fan off", st.fan_run, 0u);
    expect_eq_c("sa04 stepB allowed", st.fan_allowed, 1u);

    in.room_tf = 802; /* Auto → cool; coil still hot */
    tick_n(&st, &in, 5u);
    expect_eq_c("sa04 emode cool", st.eff_mode, CTRL_MODE_COOL);
    expect_eq_c("sa04 fan off", st.fan_run, 0u);
    expect_eq_u("sa04 rpm", st.fan_target_rpm, 0u);
    expect_eq_u("sa04 blk1",
                (unsigned int)(st.blocked & CTRL_BLK_COIL),
                (unsigned int)CTRL_BLK_COIL);
    expect_eq_c("sa04 why", st.fan_why, CTRL_FW_OFF_COIL);
    expect_eq_c("sa04 allowed cleared", st.fan_allowed, 0u);
}

/* W12: heating comfort floor (param 07 / 28314) blocks fan below absolute
   coil °F even when ΔT usefulness would allow it; clears above the floor. */
static void test_heat_comfort_floor(void)
{
    ctrl_in_t in;
    ctrl_state_t st;

    ctrl_in_defaults(&in);
    ctrl_init(&st);
    in.min_on_s = 0u;
    in.min_off_s = 0u;
    in.close_delay_s = 0u;
    in.fan_min_run_s = 0u;
    in.mode = CTRL_MODE_HEAT;
    in.fan = CTRL_FAN_AUTO;
    in.heat_sp_f = 72u;
    in.room_tf = 671;           /* ~67.1 °F — heat demand */
    in.comfort_floor_f = 95u;   /* 28314 = 95 °F */

    /* Step A: coil below floor but useful vs room (ΔT >> 10 °F). */
    in.coil_tf = 901;           /* 90.1 °F */
    tick_n(&st, &in, 3u);
    expect_eq_c("comfort@90 valve", st.valve_on, 1u);
    expect_eq_c("comfort@90 fan off", st.fan_run, 0u);
    expect_eq_u("comfort@90 rpm", st.fan_target_rpm, 0u);
    expect_eq_u("comfort@90 blocked",
                (unsigned int)(st.blocked & CTRL_BLK_COMFORT),
                (unsigned int)CTRL_BLK_COMFORT);
    expect_eq_c("comfort@90 why", st.fan_why, CTRL_FW_OFF_COMFORT);

    /* Step B: coil above floor → fan may run. */
    in.coil_tf = 1008;          /* 100.8 °F */
    tick_n(&st, &in, 3u);
    expect_eq_c("comfort@100 valve", st.valve_on, 1u);
    expect_eq_c("comfort@100 fan on", st.fan_run, 1u);
    expect_eq_u("comfort@100 rpm>0", st.fan_target_rpm > 0u ? 1u : 0u, 1u);
    expect_eq_u("comfort@100 blocked",
                (unsigned int)(st.blocked & CTRL_BLK_COMFORT), 0u);

    /* 0 = off: same sub-floor coil no longer blocks. */
    in.comfort_floor_f = 0u;
    in.coil_tf = 901;
    tick_n(&st, &in, 3u);
    expect_eq_c("comfort off fan on", st.fan_run, 1u);
    expect_eq_u("comfort off blocked",
                (unsigned int)(st.blocked & CTRL_BLK_COMFORT), 0u);
}

/* W06: I grows until fan demand hits 100%/max rpm, then holds (anti-windup).
   Valve-closed hold must still work. */
static void test_pid_sat_antiwindup(void)
{
    ctrl_in_t in;
    ctrl_state_t st;
    int i_at_sat;
    int integ_at_sat;
    unsigned int n;

    ctrl_in_defaults(&in);
    ctrl_init(&st);
    in.min_on_s = 0u;
    in.min_off_s = 0u;
    in.close_delay_s = 0u;
    in.mode = CTRL_MODE_HEAT;
    in.fan = CTRL_FAN_AUTO;
    in.heat_sp_f = 72u;
    in.room_tf = 670; /* 5.0 °F below SP — winds up with Ti=5 */
    in.coil_tf = 1000; /* hot coil, useful for heat */
    in.kp_x100 = 200u;
    in.ti_s = 5u;
    in.pid_interval_s = 10u;

    /* Climb until demand pegged (or give up). */
    for (n = 0u; n < 600u; n++) {
        tick_n(&st, &in, 1u);
        if (st.pid_out_pct >= 100u && st.fan_target_rpm >= in.fan_max_rpm) {
            break;
        }
    }
    expect_eq_u("sat reached out%", st.pid_out_pct >= 100u ? 1u : 0u, 1u);
    expect_eq_u("sat reached rpm", st.fan_target_rpm, in.fan_max_rpm);
    expect_eq_c("sat valve open", st.valve_on, 1u);

    /* One more PID interval so hold sees prior 100% demand. */
    tick_n(&st, &in, 10u);
    expect_eq_c("sat hold_i", st.pid_hold_i, 1u);
    i_at_sat = st.pid_i_tenth;
    integ_at_sat = st.pid_integ_tenth;

    tick_n(&st, &in, 50u); /* several more PID ticks while still saturated */
    expect_eq_u("sat out stays 100", st.pid_out_pct, 100u);
    expect_eq_c("sat hold stays", st.pid_hold_i, 1u);
    expect_eq_u("sat I frozen", (unsigned int)(st.pid_i_tenth == i_at_sat), 1u);
    expect_eq_u("sat integ frozen",
                (unsigned int)(st.pid_integ_tenth == integ_at_sat), 1u);

    /* A room fault closes the valve. Automatic then keeps stored demand
       at 0 until the valve can open again. */
    in.fault_room = 1u;
    tick_n(&st, &in, 5u);
    expect_eq_c("fault valve closed", st.valve_on, 0u);
    expect_eq_c("fault fan off", st.fan_run, 0u);
    tick_n(&st, &in, 30u);
    expect_eq_l("fault store cleared while valve closed", st.pid_integ_tenth, 0L);
    expect_eq_c("fault fan still off", st.fan_run, 0u);
    expect_eq_u("fault rpm 0", st.fan_target_rpm, 0u);
}

/* Morning recovery fills stored Auto demand. After the room sits at or
   past the setpoint the store falls. A later 0.5 °F dip then asks for a
   low speed, not the leftover maximum. Cool and Heat both do this. */
static void recover_auto_demand(ctrl_state_t *st, ctrl_in_t *in)
{
    unsigned int n;

    for (n = 0u; n < 600u; n++) {
        tick_n(st, in, 1u);
        if (st->pid_out_pct >= 100u && st->pid_integ_tenth > 2000L) {
            break;
        }
    }
}

static void wind_store_down(ctrl_state_t *st, ctrl_in_t *in)
{
    unsigned int n;
    long start;

    start = st->pid_integ_tenth;
    for (n = 0u; n < 900u; n++) {
        tick_n(st, in, 1u);
        if (st->pid_integ_tenth < start && st->pid_integ_tenth <= 2000L) {
            break;
        }
    }
}

static void test_pid_integ_winddown_mode(const char *tag, unsigned char mode)
{
    ctrl_in_t in;
    ctrl_state_t st;
    long integ_high;
    long integ_after_sp;
    long integ_wound;
    unsigned int rpm_dip;
    char name[64];

    ctrl_in_defaults(&in);
    ctrl_init(&st);
    in.min_on_s = 0u;
    in.min_off_s = 0u;
    in.close_delay_s = 0u;
    in.fan_min_run_s = 0u;
    in.mode = mode;
    in.fan = CTRL_FAN_AUTO;
    in.pid_interval_s = 10u;
    in.ti_s = 900u;
    in.kp_x100 = 2000u;

    if (mode == CTRL_MODE_HEAT) {
        in.heat_sp_f = 72u;
        in.room_tf = 670;  /* 5.0 °F below heat SP */
        in.coil_tf = 1000; /* useful heat coil */
    } else {
        in.cool_sp_f = 72u;
        in.room_tf = 770;  /* 5.0 °F above cool SP */
        in.coil_tf = 450;  /* useful cool coil */
    }

    recover_auto_demand(&st, &in);
    snprintf(name, sizeof(name), "%s morning out high", tag);
    expect_eq_u(name, st.pid_out_pct >= 90u ? 1u : 0u, 1u);
    snprintf(name, sizeof(name), "%s morning integ high", tag);
    expect_eq_u(name, st.pid_integ_tenth > 2000L ? 1u : 0u, 1u);
    snprintf(name, sizeof(name), "%s morning fan on", tag);
    expect_eq_c(name, st.fan_run, 1u);
    integ_high = st.pid_integ_tenth;

    /* A little past the setpoint: Automatic fan stays on and holds. */
    if (mode == CTRL_MODE_HEAT) {
        in.room_tf = 724; /* 0.4 °F above heat SP */
    } else {
        in.room_tf = 716; /* 0.4 °F below cool SP */
    }
    tick_n(&st, &in, 15u);
    snprintf(name, sizeof(name), "%s SP fan on", tag);
    expect_eq_c(name, st.fan_run, 1u);
    snprintf(name, sizeof(name), "%s SP rpm holding", tag);
    expect_eq_u(name, (st.fan_target_rpm >= in.fan_min_rpm) ? 1u : 0u, 1u);
    snprintf(name, sizeof(name), "%s SP why not stop", tag);
    expect_eq_u(name, (st.fan_why != CTRL_FW_OFF_SP) ? 1u : 0u, 1u);
    integ_after_sp = st.pid_integ_tenth;
    snprintf(name, sizeof(name), "%s SP store still present", tag);
    expect_eq_u(name, integ_after_sp > 0 ? 1u : 0u, 1u);

    tick_n(&st, &in, 40u);
    snprintf(name, sizeof(name), "%s store falling", tag);
    expect_eq_u(name, (st.pid_integ_tenth < integ_after_sp) ? 1u : 0u, 1u);
    snprintf(name, sizeof(name), "%s store below morning", tag);
    expect_eq_u(name, (st.pid_integ_tenth < integ_high) ? 1u : 0u, 1u);
    snprintf(name, sizeof(name), "%s still on while winding", tag);
    expect_eq_c(name, st.fan_run, 1u);
    snprintf(name, sizeof(name), "%s still holding rpm while winding", tag);
    expect_eq_u(name, (st.fan_target_rpm >= in.fan_min_rpm) ? 1u : 0u, 1u);

    wind_store_down(&st, &in);
    integ_wound = st.pid_integ_tenth;
    snprintf(name, sizeof(name), "%s store wound down", tag);
    expect_eq_u(name, (integ_wound <= 2000L) ? 1u : 0u, 1u);

    /* 0.5 °F back onto the demand side. */
    if (mode == CTRL_MODE_HEAT) {
        in.room_tf = 715;
    } else {
        in.room_tf = 725;
    }
    tick_n(&st, &in, 15u);
    rpm_dip = st.fan_target_rpm;
    snprintf(name, sizeof(name), "%s dip fan still on", tag);
    expect_eq_c(name, st.fan_run, 1u);
    snprintf(name, sizeof(name), "%s dip not max rpm", tag);
    expect_eq_u(name, (rpm_dip < in.fan_max_rpm) ? 1u : 0u, 1u);
    snprintf(name, sizeof(name), "%s dip low rpm", tag);
    expect_eq_u(name, (rpm_dip > 0u && rpm_dip <= 800u) ? 1u : 0u, 1u);
    snprintf(name, sizeof(name), "%s dip not 100 pct", tag);
    expect_eq_u(name, (st.pid_out_pct < 100u) ? 1u : 0u, 1u);
    snprintf(name, sizeof(name), "%s store grows from wound value", tag);
    expect_eq_u(name, (st.pid_integ_tenth >= integ_wound) ? 1u : 0u, 1u);

    /* Fault at the later satisfied room still keeps outputs safe. */
    if (mode == CTRL_MODE_HEAT) {
        in.room_tf = 724;
    } else {
        in.room_tf = 716;
    }
    in.fault_room = 1u;
    tick_n(&st, &in, 5u);
    snprintf(name, sizeof(name), "%s fault fan off", tag);
    expect_eq_c(name, st.fan_run, 0u);
    snprintf(name, sizeof(name), "%s fault rpm 0", tag);
    expect_eq_u(name, st.fan_target_rpm, 0u);
    snprintf(name, sizeof(name), "%s fault valve closed", tag);
    expect_eq_c(name, st.valve_on, 0u);
}

static void test_pid_integ_winddown(void)
{
    test_pid_integ_winddown_mode("heat", CTRL_MODE_HEAT);
    test_pid_integ_winddown_mode("cool", CTRL_MODE_COOL);
}

/* Heat climb from 70 °F toward 72 °F: Automatic fan speed falls as the
   room nears the setpoint, instead of staying high until a stop. */
static void test_auto_heat_climb_slows(void)
{
    ctrl_in_t in;
    ctrl_state_t st;
    unsigned int rpm_70;
    unsigned int rpm_71;
    unsigned int rpm_719;
    unsigned int rpm_720;
    unsigned int step;

    ctrl_in_defaults(&in);
    ctrl_init(&st);
    in.min_on_s = 0u;
    in.min_off_s = 0u;
    in.close_delay_s = 0u;
    in.fan_min_run_s = 0u;
    in.mode = CTRL_MODE_HEAT;
    in.fan = CTRL_FAN_AUTO;
    in.heat_sp_f = 72u;
    in.room_tf = 700;
    in.coil_tf = 1000;
    in.pid_interval_s = 10u;
    in.ti_s = 900u;
    in.kp_x100 = 2000u;

    tick_n(&st, &in, 20u);
    expect_eq_c("climb start fan on", st.fan_run, 1u);
    expect_eq_u("climb start not max",
                (st.fan_target_rpm < in.fan_max_rpm) ? 1u : 0u, 1u);
    rpm_70 = st.fan_target_rpm;

    for (step = 701u; step <= 710u; step++) {
        in.room_tf = (int)step;
        tick_n(&st, &in, 30u);
    }
    rpm_71 = st.fan_target_rpm;
    expect_eq_c("climb 71 fan on", st.fan_run, 1u);

    for (step = 711u; step <= 719u; step++) {
        in.room_tf = (int)step;
        tick_n(&st, &in, 30u);
    }
    rpm_719 = st.fan_target_rpm;
    expect_eq_c("climb 71.9 fan on", st.fan_run, 1u);
    expect_eq_u("climb slows before 72",
                (rpm_719 < rpm_71) ? 1u : 0u, 1u);
    expect_eq_u("climb 71.9 not max",
                (rpm_719 < in.fan_max_rpm) ? 1u : 0u, 1u);

    in.room_tf = 720;
    tick_n(&st, &in, 30u);
    rpm_720 = st.fan_target_rpm;
    expect_eq_c("climb 72 fan on", st.fan_run, 1u);
    expect_eq_u("climb 72 not stopped",
                (rpm_720 >= in.fan_min_rpm) ? 1u : 0u, 1u);
    expect_eq_u("climb 72 slower than 71.9 or already low",
                (rpm_720 <= rpm_719) ? 1u : 0u, 1u);
    (void)rpm_70;
}

/* Hold at 72 °F: Automatic fan stays on. At the setpoint the stored
   demand holds. Inside 0.5 °F, while the room is still away from the
   setpoint, stored demand keeps adjusting. */
static void test_auto_heat_hold_near_setpoint(void)
{
    ctrl_in_t in;
    ctrl_state_t st;
    unsigned int rpm_hold;
    unsigned int rpm_adjust;
    unsigned int n;
    unsigned int rpm_max_seen;
    long store_hold;
    long store_away;

    ctrl_in_defaults(&in);
    ctrl_init(&st);
    in.min_on_s = 0u;
    in.min_off_s = 0u;
    in.close_delay_s = 0u;
    in.fan_min_run_s = 0u;
    in.mode = CTRL_MODE_HEAT;
    in.fan = CTRL_FAN_AUTO;
    in.heat_sp_f = 72u;
    in.room_tf = 700;
    in.coil_tf = 1000;
    in.pid_interval_s = 10u;
    in.ti_s = 900u;
    in.kp_x100 = 2000u;

    /* Arrive near 72 °F the same way as the climb test. */
    tick_n(&st, &in, 20u);
    for (n = 701u; n <= 720u; n++) {
        in.room_tf = (int)n;
        tick_n(&st, &in, 30u);
    }
    expect_eq_c("hold arrive fan on", st.fan_run, 1u);

    /* Sit at 72.0 °F. The fan stays on, and the store holds. */
    in.room_tf = 720;
    tick_n(&st, &in, 120u);
    expect_eq_c("hold 72 fan on", st.fan_run, 1u);
    expect_eq_u("hold 72 rpm on",
                (st.fan_target_rpm >= in.fan_min_rpm) ? 1u : 0u, 1u);
    expect_eq_u("hold 72 not max",
                (st.fan_target_rpm < in.fan_max_rpm) ? 1u : 0u, 1u);
    rpm_hold = st.fan_target_rpm;
    store_hold = st.pid_integ_tenth;
    tick_n(&st, &in, 180u);
    expect_eq_u("hold 72 rpm steady", st.fan_target_rpm, rpm_hold);
    expect_eq_l("hold 72 store steady", st.pid_integ_tenth, store_hold);

    /* 0.1 °F below the setpoint is inside 0.5 °F. The store keeps rising. */
    in.room_tf = 719;
    tick_n(&st, &in, 40u);
    expect_eq_c("inside band fan on", st.fan_run, 1u);
    expect_eq_u("inside band store rises",
                (st.pid_integ_tenth > store_hold) ? 1u : 0u, 1u);
    expect_eq_u("inside band not max",
                (st.fan_target_rpm < in.fan_max_rpm) ? 1u : 0u, 1u);
    expect_eq_c("inside band valve open", st.valve_on, 1u);

    /* Small fluctuation around 72 °F. The fan stays on below maximum. */
    rpm_max_seen = st.fan_target_rpm;
    for (n = 0u; n < 24u; n++) {
        in.room_tf = ((n & 1u) != 0u) ? 721 : 719;
        tick_n(&st, &in, 15u);
        expect_eq_c("hold swing fan on", st.fan_run, 1u);
        expect_eq_u("hold swing rpm on",
                    (st.fan_target_rpm >= in.fan_min_rpm) ? 1u : 0u, 1u);
        if (st.fan_target_rpm > rpm_max_seen) {
            rpm_max_seen = st.fan_target_rpm;
        }
    }
    expect_eq_u("hold swing not max",
                (rpm_max_seen < in.fan_max_rpm) ? 1u : 0u, 1u);

    /* A lasting 0.2 °F error keeps adjusting, and a short stay is not
       yet at maximum speed. */
    in.room_tf = 718;
    tick_n(&st, &in, 20u);
    store_away = st.pid_integ_tenth;
    rpm_adjust = st.fan_target_rpm;
    tick_n(&st, &in, 240u);
    expect_eq_c("small error fan on", st.fan_run, 1u);
    expect_eq_u("small error store rises",
                (st.pid_integ_tenth > store_away) ? 1u : 0u, 1u);
    expect_eq_u("small error rpm rises",
                (st.fan_target_rpm >= rpm_adjust) ? 1u : 0u, 1u);
    expect_eq_u("small error not yet max",
                (st.fan_target_rpm < in.fan_max_rpm) ? 1u : 0u, 1u);
    expect_eq_u("small error not 100 pct",
                (st.pid_out_pct < 100u) ? 1u : 0u, 1u);
    expect_eq_c("small error valve open", st.valve_on, 1u);
}

/* Faults still stop Automatic fan, and a cooling coil fault still
   closes the valve. */
static void test_auto_faults_still_stop(void)
{
    ctrl_in_t in;
    ctrl_state_t st;

    ctrl_in_defaults(&in);
    ctrl_init(&st);
    in.min_on_s = 0u;
    in.min_off_s = 0u;
    in.mode = CTRL_MODE_HEAT;
    in.fan = CTRL_FAN_AUTO;
    in.heat_sp_f = 72u;
    in.room_tf = 700; /* short of the setpoint so Automatic fan starts */
    in.coil_tf = 1000;
    tick_n(&st, &in, 20u);
    expect_eq_c("auto hold pre-fault fan", st.fan_run, 1u);

    in.fault_room = 1u;
    tick_n(&st, &in, 2u);
    expect_eq_c("auto room fault fan off", st.fan_run, 0u);
    expect_eq_u("auto room fault rpm 0", st.fan_target_rpm, 0u);
    expect_eq_c("auto room fault valve", st.valve_on, 0u);

    ctrl_in_defaults(&in);
    ctrl_init(&st);
    in.min_on_s = 0u;
    in.min_off_s = 0u;
    in.mode = CTRL_MODE_COOL;
    in.fan = CTRL_FAN_AUTO;
    in.cool_sp_f = 72u;
    in.room_tf = 726;
    in.coil_tf = 450;
    tick_n(&st, &in, 20u);
    expect_eq_c("auto cool pre-fault valve", st.valve_on, 1u);
    expect_eq_c("auto cool pre-fault fan", st.fan_run, 1u);

    in.fault_coil = 1u;
    tick_n(&st, &in, 2u);
    expect_eq_c("auto coil fault valve closed", st.valve_on, 0u);
    expect_eq_c("auto coil fault fan off", st.fan_run, 0u);
}

/* Auto heat and Auto cool: while the steady fan speed is above zero,
   the valve stays open, including at the setpoint and a little past it.
   A room fault and a cooling coil fault still close the valve. */
static void test_auto_valve_stays_open_while_fan_runs(void)
{
    ctrl_in_t in;
    ctrl_state_t st;

    ctrl_in_defaults(&in);
    ctrl_init(&st);
    in.min_on_s = 0u;
    in.min_off_s = 0u;
    in.close_delay_s = 30u;
    in.fan_min_run_s = 0u;
    in.mode = CTRL_MODE_HEAT;
    in.fan = CTRL_FAN_AUTO;
    in.heat_sp_f = 72u;
    in.room_tf = 700;
    in.coil_tf = 1000;
    tick_n(&st, &in, 40u);
    expect_eq_c("heat auto start valve", st.valve_on, 1u);

    in.room_tf = 720; /* at the heat setpoint */
    tick_n(&st, &in, 200u);
    expect_eq_c("heat auto at SP fan on", st.fan_run, 1u);
    expect_eq_u("heat auto at SP rpm",
                (st.fan_target_rpm > 0u) ? 1u : 0u, 1u);
    expect_eq_c("heat auto at SP valve open", st.valve_on, 1u);

    in.room_tf = 724; /* 0.4 °F past SP, still inside the Auto hold */
    tick_n(&st, &in, 80u);
    expect_eq_c("heat auto past SP fan on", st.fan_run, 1u);
    expect_eq_u("heat auto past SP rpm",
                (st.fan_target_rpm > 0u) ? 1u : 0u, 1u);
    expect_eq_c("heat auto past SP valve open", st.valve_on, 1u);

    in.fault_room = 1u;
    tick_n(&st, &in, 2u);
    expect_eq_c("heat auto fault valve closed", st.valve_on, 0u);
    expect_eq_c("heat auto fault fan off", st.fan_run, 0u);

    ctrl_in_defaults(&in);
    ctrl_init(&st);
    in.min_on_s = 0u;
    in.min_off_s = 0u;
    in.close_delay_s = 30u;
    in.fan_min_run_s = 0u;
    in.mode = CTRL_MODE_COOL;
    in.fan = CTRL_FAN_AUTO;
    in.cool_sp_f = 72u;
    in.room_tf = 740;
    in.coil_tf = 450;
    tick_n(&st, &in, 40u);
    expect_eq_c("cool auto start valve", st.valve_on, 1u);

    in.room_tf = 720; /* at the cool setpoint */
    tick_n(&st, &in, 200u);
    expect_eq_c("cool auto at SP fan on", st.fan_run, 1u);
    expect_eq_u("cool auto at SP rpm",
                (st.fan_target_rpm > 0u) ? 1u : 0u, 1u);
    expect_eq_c("cool auto at SP valve open", st.valve_on, 1u);

    in.room_tf = 716; /* 0.4 °F past SP, still inside the Auto hold */
    tick_n(&st, &in, 80u);
    expect_eq_c("cool auto past SP fan on", st.fan_run, 1u);
    expect_eq_u("cool auto past SP rpm",
                (st.fan_target_rpm > 0u) ? 1u : 0u, 1u);
    expect_eq_c("cool auto past SP valve open", st.valve_on, 1u);

    in.fault_coil = 1u;
    tick_n(&st, &in, 2u);
    expect_eq_c("cool auto coil fault valve closed", st.valve_on, 0u);
    expect_eq_c("cool auto coil fault fan off", st.fan_run, 0u);
}

/* W14: gain scheduling (28415) scales Kp by ref/(coil−room), clamp 0.5..2.0.
   Matrix: ref=20, room~67 / coil~115 → ×0.5 floor; coil~80 → ~×1.5. */
static void test_gain_scheduling(void)
{
    ctrl_in_t in;
    ctrl_state_t st;
    int p_off;
    int p_hot;
    int p_mild;

    ctrl_in_defaults(&in);
    ctrl_init(&st);
    in.min_on_s = 0u;
    in.min_off_s = 0u;
    in.close_delay_s = 0u;
    in.fan_min_run_s = 0u;
    in.mode = CTRL_MODE_HEAT;
    in.fan = CTRL_FAN_AUTO;
    in.heat_sp_f = 68u;
    in.room_tf = 670;   /* 67.0 °F — 1.0 °F below SP */
    in.coil_tf = 1150;  /* 115 °F — ΔT 48 */
    in.kp_x100 = 1000u; /* 10 %/°F → unscaled P = 100 tenths */
    in.ti_s = 0u;       /* P only for clean 46908 compare */
    in.pid_interval_s = 10u;
    in.gain_ref_f = 0u;

    tick_n(&st, &in, 15u); /* open valve + one PID step */
    expect_eq_c("gs valve open", st.valve_on, 1u);
    p_off = st.pid_p_tenth;
    expect_eq_u("gs off P", (unsigned int)p_off, 100u);

    /* Hot coil: 20/48 → 0.417 → floor 0.5 → P = 50 */
    in.gain_ref_f = 20u;
    tick_n(&st, &in, 10u);
    p_hot = st.pid_p_tenth;
    expect_eq_u("gs hot P half", (unsigned int)p_hot, 50u);
    expect_eq_u("gs hot smaller", (unsigned int)(p_hot < p_off), 1u);

    /* Mild coil: 20/13 → ~1.538 → P ≈ 153 */
    in.coil_tf = 800; /* 80 °F — ΔT 13 */
    tick_n(&st, &in, 10u);
    p_mild = st.pid_p_tenth;
    expect_near_i("gs mild P", p_mild, 153, 2);
    expect_eq_u("gs mild larger than hot", (unsigned int)(p_mild > p_hot), 1u);
    expect_eq_u("gs mild larger than off", (unsigned int)(p_mild > p_off), 1u);

    /* Off again restores unscaled P at same coil/room */
    in.gain_ref_f = 0u;
    in.coil_tf = 1150;
    tick_n(&st, &in, 10u);
    expect_eq_u("gs restore P", (unsigned int)st.pid_p_tenth, 100u);
}

static void heat_auto_ready(ctrl_in_t *in, ctrl_state_t *st)
{
    ctrl_in_defaults(in);
    ctrl_init(st);
    in->min_on_s = 0u;
    in->min_off_s = 0u;
    in->close_delay_s = 0u;
    in->fan_min_run_s = 0u;
    in->mode = CTRL_MODE_HEAT;
    in->fan = CTRL_FAN_AUTO;
    in->heat_sp_f = 72u;
    in->cool_sp_f = 78u;
    in->room_tf = 710;
    in->coil_tf = 1000;
    in->pid_interval_s = 10u;
    in->ti_s = 900u;
    in->kp_x100 = 2000u;
}

/* One outer-loop update with Kp 20, Ti 900, interval 10. */
static void test_store_step_counts(void)
{
    ctrl_in_t in;
    ctrl_state_t st;
    long before;
    unsigned int n;

    heat_auto_ready(&in, &st);
    tick_n(&st, &in, 20u);
    expect_eq_c("step valve open", st.valve_on, 1u);
    st.pid_integ_tenth = 0L;
    in.room_tf = 710; /* +1.0 °F */
    tick_n(&st, &in, 10u);
    expect_eq_l("plus 1.0 F adds 2222", st.pid_integ_tenth, 2222L);

    st.pid_integ_tenth = 10000L;
    in.room_tf = 729; /* -0.9 °F, still inside the 1.0 °F stop */
    tick_n(&st, &in, 10u);
    expect_eq_l("minus 0.9 F subtracts 2000", st.pid_integ_tenth, 8000L);

    /* -0.9 °F stays inside the immediate stop, but the satisfied stop
       still needs 2 minutes of zero demand. This 10 s check does not wait. */
    /* -1.0 °F is the immediate Automatic fan stop. The store is cleared there. */
    st.pid_integ_tenth = 10000L;
    in.room_tf = 730;
    tick_n(&st, &in, 10u);
    expect_eq_l("minus 1.0 F stop clears store", st.pid_integ_tenth, 0L);
    expect_eq_c("minus 1.0 F fan stopped", st.fan_run, 0u);

    heat_auto_ready(&in, &st);
    tick_n(&st, &in, 20u);
    in.room_tf = 719; /* +0.1 °F */
    tick_n(&st, &in, 10u);
    st.pid_integ_tenth = 0L;
    tick_n(&st, &in, 10u);
    expect_eq_l("plus 0.1 F adds 222", st.pid_integ_tenth, 222L);
    before = st.pid_integ_tenth;
    for (n = 0u; n < 99u; n++) {
        tick_n(&st, &in, 10u);
    }
    expect_eq_l("100 updates add 22200", st.pid_integ_tenth, 22200L);
    (void)before;
}

static void test_store_kp_change_and_limits(void)
{
    ctrl_in_t in;
    ctrl_state_t st;
    long held;

    heat_auto_ready(&in, &st);
    tick_n(&st, &in, 20u);
    in.room_tf = 720;
    tick_n(&st, &in, 10u);
    st.pid_integ_tenth = 40000L;
    in.kp_x100 = 1000u;
    tick_n(&st, &in, 10u);
    expect_eq_l("kp change does not jump store", st.pid_integ_tenth, 40000L);

    in.gain_ref_f = 20u;
    in.coil_tf = 820;
    held = st.pid_integ_tenth;
    tick_n(&st, &in, 10u);
    expect_eq_l("gain schedule does not jump store", st.pid_integ_tenth, held);

    heat_auto_ready(&in, &st);
    in.kp_x100 = 65535u;
    in.ti_s = 1u;
    in.pid_interval_s = 65535u;
    in.room_tf = 500; /* more than 10 F, capped at use */
    tick_n(&st, &in, 70u);
    expect_eq_u("extreme store within range",
                (st.pid_integ_tenth >= 0L && st.pid_integ_tenth <= 1000000L) ? 1u : 0u,
                1u);
    expect_eq_u("extreme output within 100",
                (st.pid_out_pct <= 100u) ? 1u : 0u, 1u);
    expect_eq_u("extreme P within 16-bit",
                (st.pid_p_tenth <= 20000 && st.pid_p_tenth >= -20000) ? 1u : 0u, 1u);
}

static void test_store_clear_and_hold(void)
{
    ctrl_in_t in;
    ctrl_state_t st;
    long held;

    heat_auto_ready(&in, &st);
    tick_n(&st, &in, 40u);
    expect_eq_u("clear setup store", (st.pid_integ_tenth > 0L) ? 1u : 0u, 1u);

    in.on_off = 0u;
    tick_n(&st, &in, 2u);
    expect_eq_l("unit off clears store", st.pid_integ_tenth, 0L);

    heat_auto_ready(&in, &st);
    tick_n(&st, &in, 40u);
    in.fan = CTRL_FAN_LOW;
    tick_n(&st, &in, 2u);
    expect_eq_l("leave auto clears store", st.pid_integ_tenth, 0L);

    heat_auto_ready(&in, &st);
    tick_n(&st, &in, 40u);
    in.mode = CTRL_MODE_COOL;
    in.room_tf = 800;
    in.coil_tf = 450;
    tick_n(&st, &in, 2u);
    expect_eq_l("heat to cool clears store", st.pid_integ_tenth, 0L);

    heat_auto_ready(&in, &st);
    tick_n(&st, &in, 40u);
    in.room_tf = 730;
    tick_n(&st, &in, 2u);
    expect_eq_l("1.0 F stop clears store", st.pid_integ_tenth, 0L);

    heat_auto_ready(&in, &st);
    tick_n(&st, &in, 40u);
    held = st.pid_integ_tenth;
    in.fault_coil = 1u;
    tick_n(&st, &in, 20u);
    expect_eq_l("temporary block holds store", st.pid_integ_tenth, held);
    expect_eq_c("temporary block fan off", st.fan_run, 0u);
}

static void test_store_original_rules(void)
{
    ctrl_in_t in;
    ctrl_state_t st;
    long held;
    long after_near;
    long after_far;

    ctrl_in_defaults(&in);
    expect_eq_u("default kp", in.kp_x100, 2000u);
    expect_eq_u("default ti", in.ti_s, 900u);
    expect_eq_u("default td", in.td_s, 0u);
    expect_eq_u("default interval", in.pid_interval_s, 10u);

    heat_auto_ready(&in, &st);
    tick_n(&st, &in, 20u);
    st.pid_integ_tenth = 20000L;
    in.room_tf = 715; /* error fell from 1.0 F to 0.5 F, still positive */
    tick_n(&st, &in, 10u);
    expect_eq_u("approach rule gone",
                (st.pid_integ_tenth > 20000L) ? 1u : 0u, 1u);

    heat_auto_ready(&in, &st);
    tick_n(&st, &in, 20u);
    in.room_tf = 720;
    tick_n(&st, &in, 10u);
    st.pid_integ_tenth = 20000L;
    tick_n(&st, &in, 10u);
    expect_eq_l("zero error holds store", st.pid_integ_tenth, 20000L);

    heat_auto_ready(&in, &st);
    tick_n(&st, &in, 20u);
    st.pid_integ_tenth = 20000L;
    in.room_tf = 724; /* -0.4 F */
    tick_n(&st, &in, 10u);
    after_near = st.pid_integ_tenth;
    expect_eq_l("minus 0.4 F subtracts 888", after_near, 20000L - 888L);

    heat_auto_ready(&in, &st);
    tick_n(&st, &in, 20u);
    st.pid_integ_tenth = 20000L;
    in.room_tf = 728; /* -0.8 F */
    tick_n(&st, &in, 10u);
    after_far = st.pid_integ_tenth;
    expect_eq_l("minus 0.8 F subtracts 1777", after_far, 20000L - 1777L);
    expect_eq_u("farther past subtracts more",
                ((20000L - after_far) > (20000L - after_near)) ? 1u : 0u, 1u);

    heat_auto_ready(&in, &st);
    tick_n(&st, &in, 40u);
    held = st.pid_integ_tenth;
    in.ti_s = 0u;
    tick_n(&st, &in, 2u);
    expect_eq_l("ti 0 clears store", st.pid_integ_tenth, 0L);
    (void)held;

    heat_auto_ready(&in, &st);
    in.room_tf = 670;
    tick_n(&st, &in, 200u);
    expect_eq_u("sat setup out", (st.pid_out_pct >= 100u) ? 1u : 0u, 1u);
    held = st.pid_integ_tenth;
    tick_n(&st, &in, 10u);
    expect_eq_l("100 percent blocks positive step", st.pid_integ_tenth, held);
    in.room_tf = 726; /* past setpoint, still inside the 1.0 F stop */
    tick_n(&st, &in, 10u);
    expect_eq_u("negative error still reduces at 100",
                (st.pid_integ_tenth < held) ? 1u : 0u, 1u);

    heat_auto_ready(&in, &st);
    tick_n(&st, &in, 40u);
    held = st.pid_integ_tenth;
    in.fault_coil = 1u;
    tick_n(&st, &in, 10u);
    expect_eq_l("block holds positive step", st.pid_integ_tenth, held);
    in.room_tf = 726;
    tick_n(&st, &in, 10u);
    expect_eq_u("negative error still reduces while blocked",
                (st.pid_integ_tenth < held) ? 1u : 0u, 1u);

    heat_auto_ready(&in, &st);
    tick_n(&st, &in, 20u);
    in.kp_x100 = 1000u;
    st.pid_integ_tenth = 0L;
    in.room_tf = 710;
    tick_n(&st, &in, 10u);
    expect_eq_l("later step uses new kp", st.pid_integ_tenth, 1111L);
}

/* Automatic satisfied stop: close threshold plus 2 minutes of zero
   demand, immediate stop at 1.0 °F past, and restart on the open
   threshold. Cool mirrors heat. */
static void auto_sat_run_until_zero(ctrl_state_t *st, ctrl_in_t *in)
{
    unsigned int n;

    for (n = 0u; n < 400u; n++) {
        tick_n(st, in, 1u);
        if (st->fan_run != 0u && st->pid_out_pct == 0u) {
            break;
        }
    }
}

static void test_auto_satisfied_mode(const char *tag, unsigned char mode)
{
    ctrl_in_t in;
    ctrl_state_t st;
    unsigned int n;
    unsigned int stops;
    char name[72];
    int past_tf;
    int at_sp;
    int restart_tf;
    int not_yet_tf;
    int flicker_a;
    int flicker_b;

    ctrl_in_defaults(&in);
    ctrl_init(&st);
    in.min_on_s = 0u;
    in.min_off_s = 0u;
    in.close_delay_s = 0u;
    in.fan_min_run_s = 0u;
    in.mode = mode;
    in.fan = CTRL_FAN_AUTO;
    in.pid_interval_s = 10u;
    in.ti_s = 900u;
    in.kp_x100 = 2000u;
    if (mode == CTRL_MODE_HEAT) {
        in.heat_sp_f = 68u;
        in.room_tf = 660;
        in.coil_tf = 1000;
        at_sp = 680;
        past_tf = 683;
        restart_tf = 679;
        not_yet_tf = 680;
        flicker_a = 689;
        flicker_b = 690;
    } else {
        in.cool_sp_f = 68u;
        in.room_tf = 700;
        in.coil_tf = 450;
        at_sp = 680;
        past_tf = 677;
        restart_tf = 681;
        not_yet_tf = 680;
        flicker_a = 671;
        flicker_b = 670;
    }

    tick_n(&st, &in, 30u);
    snprintf(name, sizeof(name), "%s sat start fan", tag);
    expect_eq_c(name, st.fan_run, 1u);

    /* 0.3 °F past, then wait until total demand is 0. */
    in.room_tf = past_tf;
    auto_sat_run_until_zero(&st, &in);
    snprintf(name, sizeof(name), "%s demand reached 0", tag);
    expect_eq_u(name, st.pid_out_pct, 0u);
    snprintf(name, sizeof(name), "%s still on before 2 min", tag);
    expect_eq_c(name, st.fan_run, 1u);

    tick_n(&st, &in, 119u);
    snprintf(name, sizeof(name), "%s on at 119 s", tag);
    expect_eq_c(name, st.fan_run, 1u);
    tick_n(&st, &in, 1u);
    snprintf(name, sizeof(name), "%s stop at 120 s", tag);
    expect_eq_c(name, st.fan_run, 0u);
    snprintf(name, sizeof(name), "%s stop rpm 0", tag);
    expect_eq_u(name, st.fan_target_rpm, 0u);
    snprintf(name, sizeof(name), "%s stop store 0", tag);
    expect_eq_l(name, st.pid_integ_tenth, 0L);

    /* Still at the setpoint: stay off. */
    in.room_tf = not_yet_tf;
    tick_n(&st, &in, 20u);
    snprintf(name, sizeof(name), "%s stays off at setpoint", tag);
    expect_eq_c(name, st.fan_run, 0u);

    in.room_tf = restart_tf;
    tick_n(&st, &in, 2u);
    snprintf(name, sizeof(name), "%s restart at 0.1 short", tag);
    expect_eq_c(name, st.fan_run, 1u);
    snprintf(name, sizeof(name), "%s restart valve open", tag);
    expect_eq_c(name, st.valve_on, 1u);
    snprintf(name, sizeof(name), "%s restart min rpm", tag);
    expect_eq_u(name, st.fan_target_rpm, in.fan_min_rpm);

    /* Nonzero demand resets the 2-minute timer. */
    in.room_tf = (mode == CTRL_MODE_HEAT) ? 660 : 700;
    tick_n(&st, &in, 40u);
    in.room_tf = past_tf;
    auto_sat_run_until_zero(&st, &in);
    tick_n(&st, &in, 60u);
    snprintf(name, sizeof(name), "%s mid timer still on", tag);
    expect_eq_c(name, st.fan_run, 1u);
    in.room_tf = (mode == CTRL_MODE_HEAT) ? 670 : 690; /* short again */
    tick_n(&st, &in, 20u);
    snprintf(name, sizeof(name), "%s demand reset fan on", tag);
    expect_eq_c(name, st.fan_run, 1u);
    snprintf(name, sizeof(name), "%s demand became nonzero", tag);
    expect_eq_u(name, (st.pid_out_pct > 0u) ? 1u : 0u, 1u);
    in.room_tf = past_tf;
    auto_sat_run_until_zero(&st, &in);
    tick_n(&st, &in, 119u);
    snprintf(name, sizeof(name), "%s after reset still on", tag);
    expect_eq_c(name, st.fan_run, 1u);
    tick_n(&st, &in, 1u);
    snprintf(name, sizeof(name), "%s after reset stops at 120", tag);
    expect_eq_c(name, st.fan_run, 0u);

    /* Flicker between 0.9 °F and 1.0 °F past the setpoint: one stop, no restart. */
    ctrl_init(&st);
    in.room_tf = (mode == CTRL_MODE_HEAT) ? 660 : 700;
    tick_n(&st, &in, 30u);
    stops = 0u;
    for (n = 0u; n < 8u; n++) {
        in.room_tf = flicker_a;
        tick_n(&st, &in, 5u);
        if (st.fan_run == 0u) {
            stops++;
        }
        in.room_tf = flicker_b;
        tick_n(&st, &in, 5u);
        if (st.fan_run == 0u) {
            stops++;
        }
    }
    snprintf(name, sizeof(name), "%s flicker stopped", tag);
    expect_eq_c(name, st.fan_run, 0u);
    snprintf(name, sizeof(name), "%s flicker no restart", tag);
    expect_eq_u(name, (stops > 0u) ? 1u : 0u, 1u);
    in.room_tf = flicker_a;
    tick_n(&st, &in, 30u);
    snprintf(name, sizeof(name), "%s flicker stays off", tag);
    expect_eq_c(name, st.fan_run, 0u);

    /* Immediate 1.0 °F stop, even if the 2-minute timer has not finished. */
    ctrl_init(&st);
    in.room_tf = (mode == CTRL_MODE_HEAT) ? 660 : 700;
    tick_n(&st, &in, 30u);
    in.room_tf = flicker_b;
    tick_n(&st, &in, 1u);
    snprintf(name, sizeof(name), "%s immediate 1.0 stop", tag);
    expect_eq_c(name, st.fan_run, 0u);

    /* Power-up short of setpoint runs. Power-up at or past starts satisfied. */
    ctrl_init(&st);
    in.room_tf = (mode == CTRL_MODE_HEAT) ? 670 : 690;
    tick_n(&st, &in, 2u);
    snprintf(name, sizeof(name), "%s power-up short runs", tag);
    expect_eq_c(name, st.fan_run, 1u);
    ctrl_init(&st);
    in.room_tf = at_sp;
    tick_n(&st, &in, 2u);
    snprintf(name, sizeof(name), "%s power-up at SP satisfied", tag);
    expect_eq_c(name, st.fan_run, 0u);

    /* Leaving Automatic and coming back resets the state. */
    ctrl_init(&st);
    in.room_tf = (mode == CTRL_MODE_HEAT) ? 660 : 700;
    tick_n(&st, &in, 20u);
    in.room_tf = flicker_b;
    tick_n(&st, &in, 2u);
    snprintf(name, sizeof(name), "%s stopped before re-enter", tag);
    expect_eq_c(name, st.fan_run, 0u);
    in.fan = CTRL_FAN_LOW;
    in.room_tf = (mode == CTRL_MODE_HEAT) ? 670 : 690;
    tick_n(&st, &in, 2u);
    in.fan = CTRL_FAN_AUTO;
    tick_n(&st, &in, 2u);
    snprintf(name, sizeof(name), "%s re-enter Automatic runs", tag);
    expect_eq_c(name, st.fan_run, 1u);

    (void)at_sp;
}

static void test_auto_satisfied_stop(void)
{
    ctrl_in_t in;
    ctrl_state_t st;

    test_auto_satisfied_mode("heat", CTRL_MODE_HEAT);
    test_auto_satisfied_mode("cool", CTRL_MODE_COOL);

    /* Heat to cool resets: a cool room that is short starts running. */
    ctrl_in_defaults(&in);
    ctrl_init(&st);
    in.min_on_s = 0u;
    in.min_off_s = 0u;
    in.fan_min_run_s = 0u;
    in.mode = CTRL_MODE_HEAT;
    in.fan = CTRL_FAN_AUTO;
    in.heat_sp_f = 68u;
    in.cool_sp_f = 72u;
    in.room_tf = 690;
    in.coil_tf = 1000;
    tick_n(&st, &in, 5u);
    expect_eq_c("heat satisfied before mode change", st.fan_run, 0u);
    in.mode = CTRL_MODE_COOL;
    in.room_tf = 740;
    in.coil_tf = 450;
    tick_n(&st, &in, 2u);
    expect_eq_c("heat to cool short runs", st.fan_run, 1u);

    /* Safety still wins over a satisfied restart wait. */
    ctrl_in_defaults(&in);
    ctrl_init(&st);
    in.min_on_s = 0u;
    in.min_off_s = 0u;
    in.mode = CTRL_MODE_HEAT;
    in.fan = CTRL_FAN_AUTO;
    in.heat_sp_f = 68u;
    in.room_tf = 660;
    in.coil_tf = 1000;
    tick_n(&st, &in, 20u);
    expect_eq_c("safety setup fan on", st.fan_run, 1u);
    in.fault_room = 1u;
    tick_n(&st, &in, 2u);
    expect_eq_c("safety fault fan off", st.fan_run, 0u);
    expect_eq_c("safety fault valve closed", st.valve_on, 0u);
    in.fault_room = 0u;
    tick_n(&st, &in, 2u);
    expect_eq_c("safety clear short runs", st.fan_run, 1u);

    /* Comfort floor still stops heat fan. */
    in.comfort_floor_f = 90u;
    in.coil_tf = 800;
    tick_n(&st, &in, 2u);
    expect_eq_c("comfort floor fan off", st.fan_run, 0u);
    expect_eq_c("comfort floor why", st.fan_why, CTRL_FW_OFF_COMFORT);

    /* Restart requests the valve at 0.1 °F short, and waits out minimum-off. */
    ctrl_in_defaults(&in);
    ctrl_init(&st);
    in.min_on_s = 0u;
    in.min_off_s = 30u;
    in.close_delay_s = 0u;
    in.fan_min_run_s = 0u;
    in.mode = CTRL_MODE_HEAT;
    in.fan = CTRL_FAN_AUTO;
    in.heat_sp_f = 68u;
    in.room_tf = 660;
    in.coil_tf = 1000;
    tick_n(&st, &in, 20u);
    expect_eq_c("minoff setup valve", st.valve_on, 1u);
    in.room_tf = 690;
    tick_n(&st, &in, 3u);
    expect_eq_c("minoff after stop valve closed", st.valve_on, 0u);
    expect_eq_c("minoff after stop fan off", st.fan_run, 0u);
    in.room_tf = 679;
    tick_n(&st, &in, 2u);
    expect_eq_c("minoff wait valve still closed", st.valve_on, 0u);
    expect_eq_c("minoff wait fan still off", st.fan_run, 0u);
    expect_eq_l("minoff wait store 0", st.pid_integ_tenth, 0L);
    expect_eq_u("minoff wait demand 0", st.pid_out_pct, 0u);
    tick_n(&st, &in, 40u);
    expect_eq_c("minoff done valve open", st.valve_on, 1u);
    expect_eq_c("minoff done fan on", st.fan_run, 1u);

    /* Fixed heat speed does not wait for minimum-off if the coil is useful. */
    ctrl_in_defaults(&in);
    ctrl_init(&st);
    in.min_on_s = 0u;
    in.min_off_s = 30u;
    in.close_delay_s = 0u;
    in.fan_min_run_s = 0u;
    in.fan = CTRL_FAN_LOW;
    in.mode = CTRL_MODE_HEAT;
    in.heat_sp_f = 68u;
    in.room_tf = 670;
    in.coil_tf = 1000;
    tick_n(&st, &in, 5u);
    expect_eq_c("fixed heat valve open", st.valve_on, 1u);
    expect_eq_c("fixed heat fan on", st.fan_run, 1u);
    in.room_tf = 684;
    tick_n(&st, &in, 3u);
    expect_eq_c("fixed heat valve closed", st.valve_on, 0u);
    expect_eq_c("fixed heat fan stopped past close", st.fan_run, 0u);
    in.room_tf = 670;
    tick_n(&st, &in, 2u);
    expect_eq_c("fixed heat valve still min-off", st.valve_on, 0u);
    expect_eq_c("fixed heat fan runs with closed valve", st.fan_run, 1u);
}

/* Once Automatic is satisfied, the valve stays open through the close
   delay and then closes, even if the room has returned to the setpoint. */
static void test_auto_satisfied_closes_valve(void)
{
    ctrl_in_t in;
    ctrl_state_t st;

    ctrl_in_defaults(&in);
    ctrl_init(&st);
    in.min_on_s = 0u;
    in.min_off_s = 0u;
    in.close_delay_s = 30u;
    in.fan_min_run_s = 0u;
    in.mode = CTRL_MODE_HEAT;
    in.fan = CTRL_FAN_AUTO;
    in.heat_sp_f = 68u;
    in.room_tf = 660;
    in.coil_tf = 1000;
    tick_n(&st, &in, 20u);
    expect_eq_c("sat close setup valve", st.valve_on, 1u);
    expect_eq_c("sat close setup fan", st.fan_run, 1u);

    in.room_tf = 690;
    tick_n(&st, &in, 2u);
    expect_eq_c("sat close fan stopped", st.fan_run, 0u);
    expect_eq_c("sat close valve waits", st.valve_on, 1u);

    in.room_tf = 680;
    tick_n(&st, &in, 20u);
    expect_eq_c("sat close still open at setpoint", st.valve_on, 1u);
    expect_eq_c("sat close fan stays off", st.fan_run, 0u);

    tick_n(&st, &in, 20u);
    expect_eq_c("sat close valve closed after delay", st.valve_on, 0u);
    expect_eq_c("sat close fan still off", st.fan_run, 0u);

    in.room_tf = 679;
    tick_n(&st, &in, 2u);
    expect_eq_c("sat close restart valve", st.valve_on, 1u);
    expect_eq_c("sat close restart fan", st.fan_run, 1u);

    /* Cool uses the same close after the satisfied stop. */
    ctrl_in_defaults(&in);
    ctrl_init(&st);
    in.min_on_s = 0u;
    in.min_off_s = 0u;
    in.close_delay_s = 30u;
    in.fan_min_run_s = 0u;
    in.mode = CTRL_MODE_COOL;
    in.fan = CTRL_FAN_AUTO;
    in.cool_sp_f = 68u;
    in.room_tf = 700;
    in.coil_tf = 450;
    tick_n(&st, &in, 20u);
    expect_eq_c("cool sat close setup valve", st.valve_on, 1u);
    in.room_tf = 670;
    tick_n(&st, &in, 2u);
    expect_eq_c("cool sat close fan stopped", st.fan_run, 0u);
    in.room_tf = 680;
    tick_n(&st, &in, 20u);
    expect_eq_c("cool sat close still open", st.valve_on, 1u);
    tick_n(&st, &in, 20u);
    expect_eq_c("cool sat close valve closed", st.valve_on, 0u);
}

/* Slow heat room. Minimum speed cannot hold a steady 8 F/hour loss.
   A 1.5 F/hour loss is less than minimum speed can deliver. */
static void heat_plant_step(double *room_f, double *coil_f,
                            unsigned char valve_on, unsigned int rpm,
                            double loss_f_per_h)
{
    double target;
    double heat;

    target = (valve_on != 0u) ? 105.0 : *room_f;
    *coil_f += (target - *coil_f) * 0.02;
    heat = 0.0;
    if (valve_on != 0u && rpm > 0u) {
        heat = ((double)rpm / 500.0) * (*coil_f - *room_f) * (4.0 / 3600.0) / 32.0;
    }
    *room_f += heat - (loss_f_per_h / 3600.0);
}

static void test_auto_settle_and_cycle(void)
{
    ctrl_in_t in;
    ctrl_state_t st;
    double room_f;
    double coil_f;
    unsigned int t;
    unsigned int window;
    unsigned int fan_on_s;
    unsigned int rpm_sum;
    unsigned int rpm_n;
    double err_sum;
    double room_min;
    double room_max;
    unsigned int starts;
    unsigned char prev_run;
    double mean_err;
    double cycles_per_h;

    ctrl_in_defaults(&in);
    ctrl_init(&st);
    in.mode = CTRL_MODE_HEAT;
    in.fan = CTRL_FAN_AUTO;
    in.heat_sp_f = 68u;
    in.coil_tf = 640;
    room_f = 64.0;
    coil_f = 64.0;

    window = 0u;
    fan_on_s = 0u;
    rpm_sum = 0u;
    rpm_n = 0u;
    err_sum = 0.0;
    for (t = 0u; t < 21600u; t++) {
        in.room_tf = (int)(room_f * 10.0 + 0.5);
        in.coil_tf = (int)(coil_f * 10.0 + 0.5);
        in.fan_meas_rpm = (st.fan_run != 0u) ? st.fan_target_rpm : 0u;
        ctrl_tick_1s(&st, &in);
        ctrl_tick_pid(&st, &in);
        heat_plant_step(&room_f, &coil_f, st.valve_on, st.fan_target_rpm, 8.0);
        if (t >= 18000u) {
            window++;
            if (st.fan_run != 0u) {
                fan_on_s++;
            }
            rpm_sum += st.fan_target_rpm;
            rpm_n++;
            err_sum += room_f - 68.0;
            if (in.room_tf < 679 || in.room_tf > 681) {
                expect_eq_u("settle reading stays within 0.1", 0u, 1u);
            }
        }
    }
    mean_err = err_sum / (double)window;
    printf("  settle sim: fan on %u/%u s, mean rpm %u, mean error %.3f F, room %.2f F\n",
           fan_on_s, window, (rpm_n > 0u) ? (rpm_sum / rpm_n) : 0u, mean_err, room_f);
    expect_eq_u("settle fan stays on", (fan_on_s == window) ? 1u : 0u, 1u);
    expect_eq_u("settle speed above min",
                ((rpm_sum / rpm_n) > in.fan_min_rpm + 50u) ? 1u : 0u, 1u);
    expect_eq_u("settle no lasting offset",
                (mean_err > -0.10 && mean_err < 0.10) ? 1u : 0u, 1u);

    ctrl_in_defaults(&in);
    ctrl_init(&st);
    in.mode = CTRL_MODE_HEAT;
    in.fan = CTRL_FAN_AUTO;
    in.heat_sp_f = 68u;
    room_f = 67.5;
    coil_f = 67.5;
    room_min = 100.0;
    room_max = 0.0;
    starts = 0u;
    prev_run = 0u;
    for (t = 0u; t < 14400u; t++) {
        in.room_tf = (int)(room_f * 10.0 + 0.5);
        in.coil_tf = (int)(coil_f * 10.0 + 0.5);
        in.fan_meas_rpm = (st.fan_run != 0u) ? st.fan_target_rpm : 0u;
        ctrl_tick_1s(&st, &in);
        ctrl_tick_pid(&st, &in);
        heat_plant_step(&room_f, &coil_f, st.valve_on, st.fan_target_rpm, 1.5);
        if (t >= 3600u) {
            if (room_f < room_min) {
                room_min = room_f;
            }
            if (room_f > room_max) {
                room_max = room_f;
            }
            if (prev_run == 0u && st.fan_run != 0u) {
                starts++;
            }
        }
        prev_run = st.fan_run;
    }
    cycles_per_h = (double)starts / 3.0;
    printf("  cycle sim: room %.2f to %.2f F, starts %u in 3 h, %.2f cycles/hour\n",
           room_min, room_max, starts, cycles_per_h);
    expect_eq_u("cycle repeats", (starts >= 2u) ? 1u : 0u, 1u);
}

static void run_unit_tests(void)
{
    printf("Unit tests...\n");
    test_cool_open_close();
    test_heat_open_close();
    test_min_on_lock();
    test_freeze_guard();
    test_coil_fault_cooling();
    test_room_fault_safe();
    test_freeze_during_min_on();
    test_room_fault_during_min_on();
    test_coil_fault_during_min_on();
    test_dehum_coil_fault_during_min_on();
    test_power_off_waits_min_on();
    test_room_source_select();
    test_override_vs_freeze();
    test_fan_only_no_valve();
    test_cool_sp_satisfied_fan_off();
    test_cool_fixed_follows_sp();
    test_override_timeout_armed();
    test_override_fan_rpm();
    test_why_codes();
    test_dht22_decode();
    test_dewpoint();
    test_dehum_valve_fan();
    test_dehum_dht_fault();
    test_cool_hot_coil_blocks_fan();
    test_heat_comfort_floor();
    test_pid_sat_antiwindup();
    test_pid_integ_winddown();
    test_auto_heat_climb_slows();
    test_auto_heat_hold_near_setpoint();
    test_auto_faults_still_stop();
    test_auto_valve_stays_open_while_fan_runs();
    test_gain_scheduling();
    test_store_step_counts();
    test_store_kp_change_and_limits();
    test_store_clear_and_hold();
    test_store_original_rules();
    test_auto_satisfied_stop();
    test_auto_satisfied_closes_valve();
    test_auto_settle_and_cycle();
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

static void setup_humid_dehum(ctrl_in_t *in, sim_t *sim)
{
    in->mode = CTRL_MODE_DEHUM;
    in->fan = CTRL_FAN_AUTO;
    in->min_on_s = 30u;
    in->min_off_s = 30u;
    in->humid_tgt = 50u;
    in->humid_band = 3u;
    in->humid_x10 = 650u; /* 65 % */
    in->humid_valid = 1u;
    in->fault_dht = 0u;
    in->dew_margin_tf = 20u;
    sim->room_f = 78.0;
    sim->coil_f = 50.0;
    sim->outdoor_f = 85.0;
    sim->supply_f = 45.0;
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
    write_scenario("humid_dehum", setup_humid_dehum, 900u);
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
