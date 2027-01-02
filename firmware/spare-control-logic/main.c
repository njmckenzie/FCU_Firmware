/* Spare-board control logic + valve + fan + DHT22 (build step 7 / FF-24).

   Keeps proven path: display mux, Modbus RX IRQ + HSE 9600, EEPROM
   settings, menu, TIM3 fan PWM / PE2 tach PI, PB4 / pin 17 → RLY1.
   Climate via firmware/control + DHT22 (FW472):
     Default PD1 / pin 38 ← PROG1 SWIM; optional CN6/PB0 via 28508.
     Internal pull-up first (no external R on SWIM harness); SWD ~2 s
     delay or Power-hold skip; split fail counters 46978–46981.
     Humidity/temp → 46811/46812; fault → 46813; dew → 46816.
     Dehumidify valve/fan + dew-point gate; DHT fail → cool + flag.

   Flash only with Nate OK. Korad 12 V on EC6+; ST-LINK SWIM/GND/RST.

   Debug (FW 409): Modbus why-event ring 46930–46939 always.
   Optional soft-UART TX on PB7 / package pin 14 when 28504=2
   (USB-TTL clip — ST-LINK V2 has no text console on SWIM).
   Includes FW 408 TIM2 S105 map fix (DHT wait hang).

   FW 411: E0 (tach fault) clears whenever PE2 / pin 34 shows a
   valid period again — not only on reboot / Power. Fan arm also
   gets a 3 s grace so Power-on does not instant-trip on a stale
   silent window while the motor/tach is already spinning up.

   FW 412: main-screen Cool LED7 / Heat LED9 follow mode (spec table);
   stop blanking the mux after each frame / EEPROM save (button flicker).

   FW 413: main-screen fan speed LEDs LED4/5/6 follow 28303 (CXI table);
   Low/Med/High steady, Auto chase High→Med→Low; ultra-low has no LED.

   FW 480: Inner fan tach publishes an 8-period average,
   rpm = 40000 / sum_ms, so a single 1 ms Low period no longer
   jumps 833/1000/1250. The PI loop itself is unchanged from FW479.

   FW 488: Automatic-fan stored demand is the demand itself.
   Each update adds Kp times the error times the interval, divided
   by Ti. The approach rule and the fixed unwind step are gone.
   Defaults are Kp 2000 and Ti 900. A version 1 climate image is
   migrated. Stored demand is cleared when the unit is off, the fan
   leaves Automatic, the mode changes between heat and cool, or
   Automatic fan stops at 1.0 °F past the setpoint. Td is stored
   and has no effect.

   FW 487: Automatic fan stays on near the active setpoint and
   settles at the speed that holds that setpoint. The room may
   swing a little around the setpoint. As the room approaches, the
   fan slows instead of staying high. A start begins at minimum
   speed. While the room is still away from the setpoint, including
   inside 0.5 °F, stored demand keeps adjusting. At the setpoint,
   stored demand holds. While that fan speed is above zero, the
   valve stays open, including at the setpoint and a little past
   it. Fixed speeds still stop on the close side of the setpoint.
   Faults still stop the fan. A cooling coil fault still closes
   the valve.

   FW 486: Holdings 28401–28404, 28410–28419, and 28508 save to EEPROM.
   A write stays after a power cycle. Defaults stay the same, including
   300 s for 28411 and 28412 when those values were never changed.
   Control still uses those holdings the same way.

   FW 485: Holdings 28408 and 28409 save to EEPROM. A write stays
   after a power cycle. Defaults stay 5 and 3 tenths of a degree.
   Fan start and stop still use those two values the same way.

   FW 484: While the room is at or past the active Cool or Heat
   setpoint, stored Automatic-fan demand winds down over time. A
   later small dip starts from that reduced store. The fan still
   stops at the setpoint. Faults still close the valve and stop the fan.

   FW 483: While 28328 = 1 and the DHT22 is healthy, a missing room
   thermistor does not raise P4. Room temperature follows the DHT22.
   If the DHT22 fails, control falls back to a good thermistor and
   28328 stays 1. If both room readings are bad, or 28328 = 0 and the
   thermistor is missing, P4 still closes the valve and stops the fan.

   FW 482: Fan feedforward seeds are Modbus holdings 28429–28432, in
   tenths of percent: ultra-low 256, Low 378, Med 448, High 543.
   Intermediate rpm interpolates between those four points. Writes
   apply at once and save with the inner-loop blob. 28428=1 restores
   PI defaults and these seeds. A FW481 EEPROM blob still loads the
   PI values and keeps the new seeds.

   FW 481: Inner fan PI parameters are live Modbus holdings 28421–28427.
   Defaults match FW480 (Kp 1.00, Ki/64, 25 rpm deadband, 100 ms, 10%
   floor, 8-period tach). Writes apply at once and save to EEPROM after
   the Modbus reply, so a proven tune survives power cycle. 28428=1
   restores those defaults and saves them. 28427 duty slew is 0 by
   default (unlimited, same as FW480).

   FW 479: Idle mux was ~100 Hz (2 ms on, shift blank stretched the frame
   to ~10 ms). PE1 rise is the short settle on every shift, and each
   slot hold is 1 ms, so a frame is about 4 ms. Dim lamps stay 1/4 of
   the LED slot. Save-scan poll from 478 is unchanged.

   FW 478: Mode / Fan settings save keeps the display on the busy mux
   rate. mux_poll after each SCL-low in the EEPROM byte routines while
   g_busy_mux is set. Bit delay stays mux-free. No trailing blank.

   FW 477: Ultra-low lights all three fan LEDs at ~1/4 luminance (mux
   duty). Fan-only mode lights Cool+Heat mode LEDs at ~1/4 luminance.

   FW 414: DHT22 host start pulse shortened from 18 ms to 8 ms.

   FW 415: main-screen Up/Down show then adjust cool/heat setpoint
   FW 416: cool/heat fan stops when SP achieved (no Cool valve→min)
   (AGENT_CONTEXT main screen; invalid in auto/fan/dehum).

   FW 417: cut Mode / Up-Down display flicker — no trailing mux blank
   after Modbus TX; mux during EEPROM page bytes; defer EEPROM while
   setpoint preview is up so rapid bumps save once when preview ends.

   FW 418: IR remote on PE0 / pin 36 (REC1). NEC demod decode (TIM2 µs);
   Power/Mode/Fan/Up/Down map to the same actions as the panel.

   FW 427: Ship bench IR_DEF_* — Power 188 / Mode 24 / Fan 0 / Up 48;
   Down 0xFF until full-burst capture. Override via 28505 / 28510–28514.

   FW 428: Clamp on_off to 0/1 on get/load/IR/panel — Modbus logs showed
   28301=188 (NEC Power cmd) from bus desync; never store cmd into on_off.

   FW 429: Runtime late-join decode — FW422's "npulses≥50 always attempt
   bits" was learn-only; Power/Mode/Fan then only flickered (capture glitch)
   with status BAD / frames=0. Same gate now applies whenever the leader
   looks truncated, so mapped keys fire without 28505 armed.

   FW 430: Runtime still BAD/BITS with frames≥1 but last_key=NONE — deep
   late-join only leaves a cmd+inv tail (≤16–20 bits). Learn had take≥16;
   runtime required take≥24 with cmd at >>16. Hunt mapped cmd⊕inv at any
   16-bit alignment; multi pstart; skip junk pairs; accept ≥34 pulses.

   FW 431: Nate Mode press → np=41, first dump bits 0xE8 ≠ 24; Mode lives
   in the undumped tail and mux tick_service during ir_wait_level corrupts
   widths (flicker). Stop mux during IR timing; midpoint 0/1 classify;
   prefer tail windows for mapped cmd⊕inv; dump pulses 0..47 (46949–46972).

   FW 432: Fan press → npulses=1 (AGC/glitch mark then GAP_IDLE abort) so
   the real NEC burst is missed. On short bursts (np<34) wait for the next
   falling edge and recapture; require a real burst before decode.

   FW 433: PE1 mux RMW can glitch PE0 (np=1, pulses[0]≈0.1–1.3 ms). Qualify
   start: require PE0 still low after ~500 µs; ignore tiny first marks;
   enable PE0 internal pull-up.

   FW 434: Fan still np=1 with ~800 µs dip (cleared FW433 gates) then
   14.5 ms GAP_IDLE commit. Non-leader first mark: wait only ~2.5 ms for
   second edge; abandon IDLE (not BAD); count false starts at 46973.

   FW 435: FW434 early-return skipped post-AGC recapture. After a
   non-leader false start, stay in capture and wait ~150 ms (chunked)
   for the next falling edge, then retry (optical AGC before real NEC).

   FW 436: Restore learn-era capture path that got np=55 Power bursts:
   simple falling→capture (no qualify), GAP_IDLE collect (no second-edge
   abandon), tick_service in ir_wait_level, PE0 no internal pull-up.
   Keep runtime late-join decode + 46973 stub.

   FW 437: Scope shows full NEC at CN8/REC1 while FW still np=1 — mux
   tick_service during ir_wait glitches PE0 mid-leader (false early rise).
   Quiet waits again; do not ir_poll mid-mux; retry capture after short np.

   FW 438: Power press → np=72 (MAX) but BAD/BITS — buffer kept the head of
   a late-join stream; cmd⊕inv lives in the undumped tail. Keep-tail slide
   when full (drop oldest 24, keep 48); Modbus dump shows last 48; late-join
   skips long gaps instead of aborting bit extract; more pstart tries.

   FW 439: Power np=57 still BITS — tail dump alone had no 188⊕inv; FW438
   skip-both on bad lo ate the next mark after phase slip. Dump first 48
   again (frame head); single-half-period resync; try odd + even pstarts.

   FW 440: Power np=57 again — head bytes [215,232=0xE8,144] match old Mode
   late-join head (cmd in pulse tail). Extract from last 32 half-periods;
   Modbus dump last 48; publish best_nbits on 46973.

   FW 441: Gree-like HVAC — GAP_IDLE was 14.5 ms, truncating at the ~20 ms
   mid-gap (np≈57, no block2). Idle ≥32 ms; IR_PULSE_MAX 140; dump base
   28506; 46973 hi = max space u100 (prove ≥100 pulses + ~20 ms gap).

   FW 442: Gree state decode — find block1 + 010 footer (byte3 0x50);
   apply Power/Mode/Fan from state fields; expose state at 46974–46977.

   FW 443: IR Up/Down use ±1 °F bumps (panel path), not absolute Gree °C→°F
   snaps (~1.8 °F). 28310/28311 are tenths (°F default; °C when 28420=0).

   FW 468: Modbus temperature I/O respects 28420 (mb_temp_f). Internal
   storage stays °F; holding SP/limits and input room/coil/DHT temps
   convert at the Modbus boundary when 28420=0 (tenths/whole °C).

   FW 444: Apply only Gree fields that changed vs last frame. First frame
   adopts Power/Mode/Fan once (no SP bump); later Up/Down stay ±1 °F.

   FW 445: Design lock — first IR frame is baseline-only (no Power/Mode/Fan
   adopt; EEPROM state stays). Relative ±1 °F Up/Down. EEPROM/menu/Modbus
   IR remote lockout (param 15 / 28322); panel never locked.

   FW 446: Display flicker — quiet IR waits froze mux ~100–180 ms (and
   32 ms on PE0 glitches from panel). Mux during long spaces only (wait
   for fall, elapsed >~4 ms); debounce PE0 falls; early-abort non-leader
   first marks with short second-edge timeout (no 32 ms quiet sit).

   FW 447: Mid-capture mux_poll looked like slow digit scan. Freeze blank
   during IR (selects_off); restore with refresh_display after. Keep
   early-abort. IR SP preview window 25 s (panel stays 8 s); baseline
   frame opens preview so next Up within window bumps.

   FW 448: IR Up always bumps when baseline exists (no show-only gate).
   Track last remote temp dir; identical frame at remote °C min/max
   re-applies ±1 °F (remote stops changing nibble; unit limits still clamp).

   FW 449: Double-tap left was cold-start baseline gate (first IR press only
   seeded prev). Seed Gree prev from unit on/mode/fan/SP at boot/load so
   first Up is a real temp delta and bumps immediately.

   FW 450: Remote UI is °F; IR carries rounded °C. Infer whole °F from press
   history (same °C bin = second °F). Apply absolute SP (not ±1 bumps).
   Persist ir_remote_f in settings v4 EEPROM.

   FW 451: Modbus 28323 R/W ir_remote_f (°F); write reseeds IR baseline.

   FW 452: Known shadow → each Up/Down is exactly ±1 °F (no multi-step
   catch-up, no bin_lo/bin_hi snap). bin_lo/hi only when ir_remote_f==0.

   FW 453: Do not invent Up/Down from bin lo/hi on same-C when dir
   unknown (that false-Downed a seeded 74→73). Ignore same-C until dir
   is known from a nibble change (or prior directed press).

   FW 454: Clock / Clock ON / Clock OFF / schedule-timer bits never affect
   the board. Ignore frames whose only deltas are timer fields (b1[4:7],
   b2[0:3]); never apply those bits. Identical frames still allow same-C
   Up/Down when dir is known.

   FW 455: Swing + fixed grille never affect the board. Ignore frames whose
   only deltas are swing (b0.6 and/or b4); combine with timer-only ignore.

   FW 456: Any non-actionable-only delta (Sleep/Light/checksum/unknown
   grille bits, not just timer+swing) is ignore — was falling into same-C
   temp path and opening SP preview (Grille / Clock OFF flicker). Identical
   frames still allow same-C Up/Down.

   FW 457: C/F → panel display units (param 12 / 28319). Accept Gree b3
   with UseFahrenheit (bit3) / TempExtra (bit2); high nibble still 0x5.
   Apply UseF → units_f; digits show °C when units_f=0 (was always °F).
   Sleep (b0.7) is non-actionable. C/F with temp re-encode skips SP path.

   FW 458: C/F both ways. Do not seed UseF from units_f (fake 1→0 edge
   stuck panel in °C). UseF edges only vs real RX prev. Remotes that never
   set UseF (b3 always 0x50): toggle units_f on identical frames (debounced)
   when no UseF=1 has been seen — C/F on this bench remote.

   FW 459: C/F identical frames were falling into same-C Down when
   temp_dir!=0 (Nate 4× C/F → heat 72→68, units stuck °F). Toggle units
   on mid-range identical frames even if temp_dir set; only keep same-C
   at nibble min/max (0 / ≥0xE).

   FW 460: Raw IR dump arm (28507=1): no keep-tail (freeze first 140 from
   start), dump_base=0, pulse regs return TIM2 ticks (not u100), mask
   UART RX IRQ during edge waits so Modbus cannot stretch marks/spaces.
   Accumulated capture window ~200 ms from first edge (still spans
   Gree ~20 ms mid-gap; idle end unchanged at ~32 ms).

   FW 461: YAP/Gree both-half decode — LSB-first 32 + 010 connector + block2
   often arrives *before* the ~20 ms gap (final gap, not mid). Was requiring
   32 post-footer bits then falling through to empty post-gap → b4–b7 stuck
   00 and b3 looked “stuck” 0x50 with no half-2 to compare. Pack rem bits
   into st[4..7] (≥16); prefer Kelvinator checksum when complete; still
   accept high-nibble 0x5 (UseF/TempExtra in low). Clear pulse buf on start.

   FW 462: Capture reliability — IR_PULSE_MAX 200 (Gree ≥140 edges; np≈129
   was near-full); raw window ≥300 ms from first edge; publish frozen pulse
   + Gree snapshot for Modbus (no torn/stale re-reads while next press
   captures); frame count bumps on every real burst (np≥MIN), not only
   decode OK; raw_arm polls PE0 during Modbus TX so dump traffic cannot
   drop the next press; block2 prefers head-aligned rem (static bitbufs,
   no post-gap replace when rem≥16).

   FW 463: Raw-arm PE0 edge dump for C/F / non-Gree — when 28507=1, any
   falling edge opens a ~1 s tick log with NO start/leader / short-glitch
   abandon; publish + bump 46942 for any np≥1 so short bursts still get a
   unique dump. Normal (non-raw) path unchanged (MIN=34, ~300 ms).

   FW 464: Absolute remote °F from Gree b4 when bit7 set:
   °F = (b4 & 0x3F) + 60; reject unless 16+(b1&0xF) == trunc((°F-32)*5/9).
   Ignore b6/b7 for setpoint. b4 bit6 = C/F lead (units toggle, SP unchanged).
   History-based ir_infer_remote_f kept only as fallback when bit7 clear.

   FW 465: LCD GT units/SP. SP always (b4&0x3F)+60 on valid frames — no
   °C-bin / Up-Down inference. Units: bit6→°C (SP unchanged); bit6 clear +
   same SP + board °C → °F; SP change → apply SP leave units; else leave.
   Same-SP repeats ignored ~1.5 s (e.g. Up at max 86 while °C).

   FW 466: °C Up/Down keep bit6 set — fix SP hold. bit6 + F changed → apply
   SP, leave °C; bit6 + F unchanged → °C, SP hold; bit6 clear + same SP +
   board °C → °F; bit6 clear + F changed → apply SP leave units.

   FW 467: Stateless every valid Gree frame: SP=(b4&0x3F)+60 always;
   units_f = !bit6 (bit6 1=°C, 0=°F); reject via b1 check. No edge-toggle,
   hold-on-bit6, or °C-bin / Up-Down inference.

   FW 419: IR capture fix — raw pulse dump (46946–46953), require a real
   leader-low before NEC, keep LEARN status on soft fails, looser bit
   windows. Diagnoses FW418 Power-press → status BAD / no 28510 store.

   FW 420: Late-join NEC — when npulses ≥ 50, accept a shortened leader
   space (~2.2 ms) and still decode bits; while learn is armed, store the
   cmd even if addr/cmd inverse check fails (bench: 55 pulses, fail SHORT).

   FW 421: Mode learn fix — arming 28505 clears NEC have_last so the next
   key is not treated as a Power repeat; learn also accepts repeat frames.

   FW 422: Deeper late-join while learning — Fan press had np=55 but
   leader-hi ≈684 (<1400), fail SHORT. Learn + npulses≥50 always attempts
   bit decode regardless of remaining leader timing.

   FW 423: Refuse to learn a NEC cmd already mapped to a different key
   (bench: Fan/Up/Down all stored 0 — Up collision). Stay LEARN-armed.

   FW 424: Learn bit-alignment search — Down press decoded as Up (48) with
   bad addr inverse (0x33^0x3A); try raw>>0..7 for addr/cmd pairs that both
   pass ⊕0xFF and do not clash, then store.

   FW 425: Learn pulse-start search — deep late-join leaves a data bit in
   pulses[0]/[1] (bench Down: lo=667 hi=1669 = NEC 1-bit). Try extracting
   NEC bits starting at pulse idx 0,2,4,… then require addr+cmd ⊕0xFF.

   FW 426: Sliding 32-bit window over all captured data bits (late-join loses
   the frame head; Down kept finding Fan's 0). Prefer windows where addr+cmd
   both ⊕0xFF and cmd is not already mapped (learn).
*/

#include "stm8s105.h"
#include "display_map.h"
#include "therm_table.h"
#include "settings.h"
#include "gap_blob.h"
#include "climate_blob.h"
#include "control.h"
#include "dht22.h"

#define FW_VERSION       488u   /* 4.88 — stored demand uses Kp * error * dt / Ti */
/* Bench-learned Chiltrix NEC cmds (KubClaude spare, 2026-11-29).
   Down still needs a full-burst capture (see ir-down-learn-stuck). */
#define IR_DEF_POWER     188u   /* 0xBC */
#define IR_DEF_MODE       24u   /* 0x18 */
#define IR_DEF_FAN         0u   /* 0x00 */
#define IR_DEF_UP         48u   /* 0x30 */
#define IR_DEF_DOWN      0xFFu  /* unmapped — learn follow-up */
#define MB_SLAVE_ADDR_DEFAULT 15u
#define MB_RX_MAX        64u
#define MB_TX_MAX        64u
#define MB_MAX_REGS      32u
#define MB_GAP_MS        4u

#define ADC_CH_ROOM  2u
#define ADC_CH_COIL  3u
#define ADC_AVG_SAMPLES  16u
#define SAMPLE_EVERY_MS  500u

#define FAULT_NONE  0
#define FAULT_ROOM  4
#define FAULT_COIL  5

#define SLOT_DIGIT_1   0
#define SLOT_LED_GROUP 1
#define SLOT_DIGIT_2   2

/* Open-drain rise before the '164 clocks a 1. 200 spins was ~0.2 ms per
   high bit and stretched the 3-slot frame to ~10 ms (~100 Hz shimmer).
   40 is the same settle Modbus TX and EEPROM already used. */
#define PE1_RISE_SPINS      40u

#define UI_MAIN        0u
#define UI_MENU_PARAM  1u
#define UI_MENU_VALUE  2u

#define BTN_HOLD_MS      10000u
/* Spec: same reading 3×, 10 ms apart. Without this, Power bounce toggles
   on_off twice (ON→OFF→ON) so one press leaves 28301=1. */
#define BTN_DEBOUNCE_MS  30u
#define MENU_TO_MS       20000u
/* Main Up/Down setpoint preview: first press shows, further bump;
   return to room temp after idle (spec 5–10 s). IR uses longer hold. */
#define SP_TO_MS         8000u
#define IR_SP_TO_MS      25000u  /* IR preview hold — next Up/Down applies */

/* Board marking → AT24C02-class: 256 B, 1-byte word addr, 8-byte pages. */
#define EE_ADDR_7BIT   0x50u
#define EE_PAGE_SIZE   8u
/* One EEPROM slice stays under 150 ms so a main-loop pass can refresh the watchdog. */
#define EE_SLICE_MS    150u
#define EE_READY_PROBES 40u
#define WD_EE_ADDR     0x80u
#define WD_EE_LEN      4u
#define WD_EE_MAGIC    0x57u

#define BIT_SET(reg, mask) \
    ((reg) = (unsigned char)((reg) | (unsigned char)(mask)))
#define BIT_CLR(reg, mask) \
    ((reg) = (unsigned char)((reg) & (unsigned char)~(unsigned char)(mask)))

/* ---- live state ---- */

static unsigned char g_pat_d1;
static unsigned char g_pat_d2;
static unsigned char g_pat_led;
/* Bits OR'd into the LED slot at ~1/4 duty (Ultra-low fan / Fan-only mode). */
static unsigned char g_pat_led_dim;
/* 0..3 phase for mux_poll LED visits while DE/TX/EEPROM is busy. */
static unsigned char g_mux_led_dim_phase;
static unsigned char g_fault_room;
static unsigned char g_fault_coil;
static int           g_room_tf;
static int           g_coil_tf;
static unsigned int  g_room_adc;
static unsigned int  g_coil_adc;
static unsigned int  g_minutes;
static unsigned int  g_ms_accum;
static unsigned int  g_mb_ok;
static unsigned int  g_mb_crc_err;
static unsigned int  g_ee_writes;
static unsigned char g_ee_err;       /* last EEPROM error → 46918 */
static unsigned char g_ee_load;      /* 0=from EE, 1=defaults → 46919 */
static unsigned char g_reset_sr;     /* RST_SR captured at boot → 46985 */
static unsigned int  g_wd_restarts;  /* watchdog restart count → 46986 */

static settings_t    g_set;
static unsigned char g_mb_addr;       /* live slave address */
static unsigned char g_pending_addr;  /* apply after reply if != 0 */
static unsigned char g_addr_pending;

static unsigned char g_ui;
static unsigned char g_menu_param;    /* 1..22 (+15 IR lock) */
static unsigned char g_menu_value;
static unsigned int  g_menu_idle_ms;
static unsigned int  g_m_hold_ms;
static unsigned char g_sp_show;       /* 1 = digits show active setpoint */
static unsigned char g_sp_from_ir;    /* 1 = IR opened preview → IR_SP_TO_MS */
static unsigned int  g_sp_idle_ms;

/* ---- fan / tach ---- */
#define FAN_PWM_ARR      552u    /* ~2.5 kHz @ HSE/8 */
#define FAN_E0_MS        3000u
/* Inner-loop defaults. Runtime values live in g_fan_* and Modbus 28421–28427. */
#define FAN_KP_X100_DEF  100u    /* 1.00 tenth-% duty per rpm; 28421 */
#define FAN_KI_DIV_DEF   64u     /* integral contribution /= this; 28422 */
#define FAN_ERR_DEAD_DEF 25u     /* rpm; bleed integral near setpoint; 28423 */
#define FAN_LOOP_MS_DEF  100u    /* PI update period; 28424 */
#define FAN_DUTY_MIN_DEF 100u    /* 10% active-low floor while running; 28425 */
#define TACH_AVG_N_DEF   8u      /* periods per published rpm; 28426 */
#define FAN_SLEW_T_DEF   0u      /* tenths-% duty step per loop; 0 = unlimited; 28427 */
#define FAN_TUNE_EE_ADDR 0x40u   /* separate from the 40-byte settings blob at 0x00 */
#define FAN_TUNE_MAGIC   0xF1u
#define FAN_TUNE_VER     2u
#define FAN_TUNE_VER_V1  1u
#define FAN_TUNE_LEN     24u
#define FAN_TUNE_LEN_V1  16u
#define FAN_SEED_ULTRA_DEF 256u  /* 25.6% at 500 rpm; 28429. Board sat near 467 rpm */
#define FAN_SEED_LOW_DEF   378u  /* 37.8% at 1000 rpm; 28430 */
#define FAN_SEED_MED_DEF   448u  /* 44.8% at 1300 rpm; 28431 */
#define FAN_SEED_HIGH_DEF  543u  /* 54.3% at 1600 rpm; 28432 */
#define TACH_PER_MIN_MS  2u      /* ~2500 rpm; reject sub-ms-looking glitches */
#define TACH_PER_MAX_MS  40u     /* ~125 rpm; slower than ultra-low */

static unsigned int  g_fan_target_rpm;
static unsigned int  g_fan_meas_rpm;
static unsigned int  g_fan_duty_t;     /* 0..1000 = tenths % PD2 low (drive) */
static unsigned int  g_tach_hz_x10;    /* tenths of Hz */
static unsigned char g_fan_e0;
static unsigned char g_fan_run;        /* 1 = closed-loop enabled */
static unsigned int  g_fan_arm_ms;     /* g_ms when fan_run last went 0→1 */
static volatile unsigned int  g_tach_period_ms; /* last full period in ms */
static volatile unsigned int  g_tach_avg_sum;   /* collecting window, ms */
static volatile unsigned char g_tach_avg_n;
static volatile unsigned int  g_tach_pub_sum;   /* last completed window, ms */
static volatile unsigned char g_tach_pub_n;
static volatile unsigned int  g_tach_half_ms;
static volatile unsigned char g_tach_have_half;
static volatile unsigned int  g_tach_last_ms;
static volatile unsigned char g_tach_lvl;
static volatile unsigned int  g_tach_edge_ms;
static volatile unsigned int  g_tach_edges;    /* PE2 level transitions → 46914 */
static volatile unsigned char g_pe2_live;      /* last sampled PE2 → 46911 */
static unsigned char g_tach_ready;             /* 1 after fan_init */
static int           g_fan_integ;
static unsigned int  g_fan_last_ms;
static unsigned int  g_fan_kp_x100;      /* 28421; Kp × 100, tenth-% / rpm */
static unsigned int  g_fan_ki_div;       /* 28422; 0 = I term off */
static unsigned int  g_fan_err_dead;     /* 28423 rpm */
static unsigned int  g_fan_loop_ms;      /* 28424 */
static unsigned int  g_fan_duty_min;     /* 28425 tenths-% */
static unsigned char g_fan_tach_avg_n;   /* 28426 */
static unsigned int  g_fan_slew_t;       /* 28427; 0 = no slew limit */
static unsigned int  g_fan_seed_ultra;   /* 28429; tenths-% at 500 rpm */
static unsigned int  g_fan_seed_low;     /* 28430; tenths-% at 1000 rpm */
static unsigned int  g_fan_seed_med;     /* 28431; tenths-% at 1300 rpm */
static unsigned int  g_fan_seed_high;    /* 28432; tenths-% at 1600 rpm */

/* ---- valve / RLY1 (PB4 / package pin 17) + control ---- */
static ctrl_state_t  g_ctrl;
static unsigned char g_ovrd_en;           /* 28501 */
static unsigned char g_ovrd_valve;        /* 28502 forced 0/1 while override on */
static unsigned int  g_ovrd_fan_rpm;      /* 28503 forced rpm; 0 = force fan off */
static unsigned int  g_valve_min_on_s;    /* 28411 */
static unsigned int  g_valve_min_off_s;   /* 28412 */
static unsigned int  g_open_thresh_tf;    /* 28408 */
static unsigned int  g_close_thresh_tf;   /* 28409 */
static unsigned int  g_close_delay_s;     /* 28410 */
static unsigned int  g_kp_x100;           /* 28401 */
static unsigned int  g_ti_s;              /* 28402 */
static unsigned char g_gain_ref_f;        /* 28415; 0 = off */
static unsigned int  g_td_s;              /* 28403 */
static unsigned int  g_pid_interval_s;    /* 28404 */
static unsigned char g_coil_on_f;         /* 28416 */
static unsigned char g_coil_off_f;        /* 28417 */
static unsigned int  g_fan_min_run_s;     /* 28419 */
static unsigned int  g_ctrl_last_ms;      /* 1 s control tick */
static unsigned char g_pe2_live_shadow;   /* PE2 level; was 46911 pre-climate */
static unsigned char g_verbosity;         /* 28504: 0=compact, 1=extra 46924–46929, 2=+PB7 UART */
static unsigned char g_humid_band;        /* 28413 % RH */
static unsigned char g_dehum_floor_f;     /* 28414 whole °F */
static unsigned int  g_dew_margin_tf;     /* 28418 tenths °F */

/* Why-event ring (always on) + optional PB7 soft-UART (28504=2). */
#define DBG_RING_N       8u
#define DBG_UART_VERB    2u   /* 28504 level that enables PB7 TX */
static unsigned int  g_dbg_ring[DBG_RING_N]; /* lo=valve_why, hi=fan_why */
static unsigned char g_dbg_ring_i;           /* next write index 0..7 */
static unsigned int  g_dbg_seq;              /* increments on each push */
static unsigned char g_dbg_last_vw;
static unsigned char g_dbg_last_fw;
static unsigned char g_dbg_have_last;

/* ---- DHT22: selectable CN6/PB0 or PROG1 SWIM/PD1 ---- */
#define DHT_INTERVAL_MS   2000u
#define DHT_START_MS      2u      /* host start low 1–2 ms (Nate FW472) */
#define DHT_FAULT_STREAK  3u
#define DHT_SWD_DELAY_MS  2000u   /* keep SWIM alive ~2 s after reset for stm8flash */
/* TIM2 @ HSE/16 ≈ 1.45 µs/tick.
   Bit0 high ~28 µs (~19 ticks), bit1 ~70 µs (~48 ticks). Mid ≈ 34 (~50 µs). */
#define DHT_BIT1_TICKS    34u
/* Level-wait timeouts in TIM2 ticks (~1.45 µs). */
#define DHT_WAIT_RESP_T   300u    /* ~430 µs — presence edges */
#define DHT_WAIT_BIT_T    200u    /* ~290 µs — per bit edge */

#define DHT_PIN_PB0       0u      /* CN6 pin 2 → PB0 / package pin 21 */
#define DHT_PIN_PD1       1u      /* PROG1 SWIM → PD1 / package pin 38 */

#define DHT_FAIL_NORESP   1u
#define DHT_FAIL_BITS     2u
#define DHT_FAIL_CSUM     3u

static unsigned int  g_dht_last_ms;
static unsigned char g_dht_fault;         /* 46813 sticky until good streak */
static unsigned char g_dht_fail_streak;
static unsigned int  g_dht_fail_count;    /* 46914 cumulative fails */
static unsigned int  g_dht_ok_count;      /* 46978 good reads */
static unsigned int  g_dht_fail_noresp;   /* 46979 */
static unsigned int  g_dht_fail_csum;     /* 46980 */
static unsigned int  g_dht_fail_bits;     /* 46981 */
static unsigned int  g_dht_exti_edges;    /* 46982 EXTI edge count (debug) */
static unsigned int  g_dht_humid_x10;     /* 46811 */
static int           g_dht_temp_tf;       /* 46812 tenths °F */
static int           g_dht_dew_tf;        /* 46816 */
static unsigned char g_dht_valid;         /* last sample OK */
static int           g_therm_room_tf;     /* raw thermistor room */
static unsigned char g_dht_last_bits;     /* bits seen last attempt (→ 46919 hi) */
static unsigned char g_dht_bit_i;
static unsigned char g_dht_hi_one[40];
static unsigned char g_dht_pin;           /* 28506: 0=PB0, 1=PD1 (default) */
static unsigned char g_swd_skip;          /* 1 = Power held at boot — leave SWIM on */
static unsigned char g_swd_done;          /* 1 = CFG_GCR.SWD already applied */

/* ---- IR remote REC1 → PE0 / package pin 36 (NEC demod, active-low) ----
   TIM2 free-runs (~1.45 µs/tick) for pulse timing. Port-E EXTI is not used
   (PE1 mux would flood it). Capture is a short busy-wait when PE0 falls. */
#define IR_MAP_POWER  0u
#define IR_MAP_MODE   1u
#define IR_MAP_FAN    2u
#define IR_MAP_UP     3u
#define IR_MAP_DOWN   4u
/* TIM2 ticks @ HSE/16 ≈ 1.45 µs. Windows tolerate ±35 %. */
#define IR_T_LEAD_LO_MIN  3500u  /* ~5.1 ms — accept late join to 9 ms mark */
#define IR_T_LEAD_LO_MAX  9000u  /* ~13 ms */
#define IR_T_LEAD_HI_MIN  1800u  /* ~2.6 ms (full ~4.5 ms) */
#define IR_T_LEAD_HI_MAX  4500u  /* ~6.5 ms */
#define IR_T_LEAD_RPT_MAX 2200u  /* repeat space ~2.25 ms */
#define IR_T_BIT_LO_MIN    150u  /* ~220 µs mark */
#define IR_T_BIT_LO_MAX   1100u  /* ~1.6 ms — allow stretched marks */
#define IR_T_BIT0_HI_MAX   850u  /* legacy; classify uses IR_T_BIT_MID */
#define IR_T_BIT1_HI_MIN   950u
#define IR_T_BIT1_HI_MAX  2500u  /* allow stretched 1-spaces */
#define IR_T_BIT_MID      1100u  /* <mid → 0-bit, ≥mid → 1-bit (~1.6 ms) */
#define IR_T_GAP_IDLE    22000u  /* ~32 ms — span Gree ~20 ms inter-block gap */
#define IR_T_RAW_WIN    206897UL /* ~300 ms @ 1.45 µs/tick — legacy raw win */
#define IR_T_RAW_WIN_1S 689655UL /* legacy 1 s window; capture now stops at IR_T_CAP */
#define IR_T_CAP       241880UL /* 350 ms @ 1.447 µs/tick. A capture can start during a Modbus reply, and that combined path stays under 500 ms. */
#define IR_T_RETRY_CHUNK 50000u  /* ~72 ms per wait (TIM2/uint16-safe) */
#define IR_RETRY_CHUNKS      3u  /* 3× ≈ 216 ms hunt after AGC false start */
#define IR_T_START_QUAL    350u  /* ~500 µs — PE0 must stay low after fall */
#define IR_T_GLITCH_MAX    200u  /* ~290 µs — first mark shorter = noise */
#define IR_T_SECOND_EDGE  1800u  /* ~2.6 ms — non-leader mark must see next edge */
#define IR_RETRY_MAX         4u  /* false-start → wait-fall → recapture tries */
#define IR_T_SCALE_100US    69u  /* ticks per 100 µs ≈ 1.45*69 */
#define IR_PULSE_MAX       200u  /* Gree full frame ~140+ half-periods */
#define IR_PULSE_SLIDE      40u  /* keep-tail drop when buffer full */
#define IR_NPULSES_MIN      34u  /* below this = AGC/glitch, not a real frame */
#define IR_T_GAP_GREE_MIN 10000u /* ~14.5 ms — mid-frame gap floor (diag) */
#define IR_STS_IDLE        0u
#define IR_STS_OK          1u
#define IR_STS_BAD         2u
#define IR_STS_REPEAT      3u
#define IR_STS_LEARN       4u
/* Fail reasons → 46946 hi (soft fails keep LEARN if armed). */
#define IR_FAIL_NONE       0u
#define IR_FAIL_SHORT      1u  /* ignored short mark (not a leader) */
#define IR_FAIL_LEAD_HI    2u
#define IR_FAIL_BITS       3u
#define IR_FAIL_CHECK      4u
#define IR_FAIL_TIMEOUT    5u

static unsigned char g_ir_prev_pe0;
static unsigned char g_ir_busy;          /* 1 while capturing (skip re-entry) */
static unsigned char g_ir_learn;         /* 0=off, 1..5 = Power..Down */
static unsigned char g_ir_last_cmd;
static unsigned int  g_ir_last_addr;
static unsigned char g_ir_status;        /* → 46941 hi */
static unsigned int  g_ir_frames;        /* → 46942 — bumps each real burst */
static unsigned char g_ir_last_key;      /* IR_MAP_* or 0xFF */
static unsigned char g_ir_have_last;     /* 1 = last_cmd valid for repeat */
static unsigned int  g_ir_pulses[IR_PULSE_MAX]; /* live TIM2 ticks */
static unsigned int  g_ir_pulses_pub[IR_PULSE_MAX]; /* frozen for Modbus dump */
static unsigned char g_ir_npulses;        /* live capture count */
static unsigned char g_ir_npulses_pub;    /* frozen count for dump */
static unsigned char g_ir_ovf;           /* edges dropped (buffer full) */
static unsigned char g_ir_fail;          /* IR_FAIL_* */
static unsigned int  g_ir_dbg_a;         /* last leader-lo ticks */
static unsigned int  g_ir_dbg_b;         /* last leader-hi ticks */
static unsigned int  g_ir_false_starts;  /* abandoned non-leader dips */
static unsigned char g_ir_bits_got;      /* → 46973 lo — best bit count last decode */
static unsigned char g_ir_max_space_u100; /* → 46973 hi — longest half-period */
static unsigned char g_ir_dump_base;     /* → 28506 — pulse dump start index */
static unsigned char g_ir_raw_arm;       /* → 28507 — 1 = raw tick dump mode */
static unsigned char g_ir_gree[8];       /* last decoded 8-byte Gree state */
static unsigned char g_ir_gree_pub[8];   /* frozen Gree for Modbus (no tear) */
static unsigned char g_ir_gree_ok;       /* 1 = g_ir_gree valid this capture */
static unsigned char g_ir_gree_prev[8];  /* previous state for key delta */
static unsigned char g_ir_gree_have_prev;
static unsigned char g_ir_gree_rx_prev;  /* 1 = prev came from a real IR RX */
static unsigned char g_ir_saw_use_f;     /* 1 = saw UseFahrenheit=1 at least once */
static unsigned int  g_ir_units_ms;      /* debounce C/F identical-toggle */
static unsigned char g_ir_temp_dir;      /* 0 none, 1 remote Up, 2 Down */
static unsigned int  g_ir_last_temp_ms;  /* debounce same-bin retransmit */

static const unsigned char DIGIT_FONT[10] = {
    (unsigned char)(SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F),
    (unsigned char)(SEG_B | SEG_C),
    (unsigned char)(SEG_A | SEG_B | SEG_D | SEG_E | SEG_G),
    (unsigned char)(SEG_A | SEG_B | SEG_C | SEG_D | SEG_G),
    (unsigned char)(SEG_B | SEG_C | SEG_F | SEG_G),
    (unsigned char)(SEG_A | SEG_C | SEG_D | SEG_F | SEG_G),
    (unsigned char)(SEG_A | SEG_C | SEG_D | SEG_E | SEG_F | SEG_G),
    (unsigned char)(SEG_A | SEG_B | SEG_C),
    (unsigned char)(SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F | SEG_G),
    (unsigned char)(SEG_A | SEG_B | SEG_C | SEG_D | SEG_F | SEG_G)
};

#define FONT_P     (unsigned char)(SEG_A | SEG_B | SEG_E | SEG_F | SEG_G)
#define FONT_E     (unsigned char)(SEG_A | SEG_D | SEG_E | SEG_F | SEG_G)
#define FONT_BLANK 0u
#define FONT_DASH  (unsigned char)(SEG_G)

static unsigned char g_rx[MB_RX_MAX];
static volatile unsigned char g_rx_len;
static volatile unsigned char g_gap_ms;
static volatile unsigned char g_txing;
static unsigned char g_clk_hse;

/* Completed RTU frame waiting for main (so TX is not nested in a mux hold). */
static unsigned char g_frame[MB_RX_MAX];
static unsigned char g_frame_len;
static volatile unsigned char g_frame_ready;

/* Mux rotation while DE/TX or EEPROM is busy. */
static unsigned char g_mux_slot;
static unsigned int  g_mux_last_ms;
static unsigned char g_busy_mux;     /* 1 = fast settle + 1 ms slots */
static unsigned char g_set_dirty;    /* defer EEPROM write past Modbus TX */
static unsigned char g_fan_tune_dirty; /* defer 28421–28432 EEPROM save */
static unsigned char g_gap_dirty;    /* defer 28408/28409 EEPROM save */
static unsigned char g_climate_dirty; /* defer climate-holding EEPROM save */
static unsigned char g_set_reload;   /* menu exit without save, waiting for EEPROM */
static settings_t    g_set_menu;     /* settings at menu entry, restored on no-save */
static unsigned char g_ir_pass_done; /* one IR capture per main-loop pass */

/* Free-running ms from TIM4 UIF (not "6 ms per frame" guesses). */
static volatile unsigned int g_ms;

static void mb_tick_1ms(void);
static void tick_service(void);
static void settings_save(void);
static void settings_mark_dirty(void);
static void fan_tune_defaults(void);
static void fan_tune_load(void);
static void fan_tune_save(void);
static void fan_tune_mark_dirty(void);
static void gap_load(void);
static void gap_save(void);
static void gap_mark_dirty(void);
static void climate_load(void);
static void climate_save(void);
static void climate_mark_dirty(void);
static void ir_seed_baseline_from_unit(void);
static void refresh_patterns(void);
static void mux_poll(void);
static void selects_off(void);
static void shift_msb_first(unsigned char pattern);
static void select_slot(unsigned char slot);
static void wait_half_ms(void);
static void refresh_led_slot(void);
static unsigned char mux_led_pattern(void);
static void fan_apply_mode(void);
static void fan_set_duty(unsigned int duty_t);
static unsigned int fan_seed_duty(unsigned int rpm);
static void fan_loop(void);
static void tach_on_pe2_level(unsigned char lvl);
static void tach_poll(void);
static void valve_drive(unsigned char on);
static void ctrl_fill_in(ctrl_in_t *in);
static void ctrl_apply_outputs(void);
static void valve_init(void);
static void control_tick(void);
static unsigned int input_get(unsigned int addr);
static void dht22_init(void);
static void dht22_poll(void);
static void dht_swd_service(void);
static void dht_apply_swd(void);
static void dht_line_release(void);
static void mode_cycle_next(void);
static void fan_button_cycle(void);
static void sp_show_clear(void);
static void bump_active_setpoint(int dir);
static void set_active_setpoint_f(unsigned char f);
static unsigned char ir_f_to_c(unsigned char f);
static unsigned char ir_c_bin_lo(unsigned char c);
static unsigned char ir_c_bin_hi(unsigned char c);
static void ir_init(void);
static void ir_poll(void);
static void ir_capture(void);
static void ir_publish_capture(void);
static unsigned char ir_pe0(void);
static unsigned char ir_pulse_u100(unsigned int ticks);
static unsigned char dht_ok_for_dehum(void);
static void dbg_uart_idle_high(void);
static void dbg_trace_control(void);

/* Editable panel params (numbers shown on digits). */
static const unsigned char MENU_PARAMS[] = {
    1u, 2u, 3u, 4u, 7u, 8u, 9u, 10u, 12u, 14u, 15u, 21u, 22u
};
#define MENU_PARAM_COUNT 13u

/* ---- timing ---- */

static void spin_n(unsigned int n)
{
    while (n != 0u) {
        volatile unsigned char inner;

        inner = 20u;
        while (inner != 0u) {
            inner--;
        }
        n--;
    }
}

static void pause_edges(void)
{
    volatile unsigned char spins;

    spins = 8u;
    while (spins != 0u) {
        spins--;
    }
}

static void timer_init_1ms(void)
{
    CLK_PCKENR1 = 0xFF;
    TIM4_CR1 = 0x00;
    if (g_clk_hse != 0u) {
        /* 11.0592 MHz / 64 → 172800 Hz; ARR=172 → 1.000 ms */
        TIM4_PSCR = 6;
        TIM4_ARR = 172u;
    } else {
        /* 16 MHz / 128; ARR=124 → 1.000 ms */
        TIM4_PSCR = 7;
        TIM4_ARR = (unsigned char)(125u - 1u);
    }
    TIM4_CNTR = 0x00;
    TIM4_EGR = TIM4_EGR_UG;
    TIM4_SR = 0x00;
    TIM4_CR1 = TIM4_CR1_CEN;
    g_ms = 0u;
    g_mux_last_ms = 0u;
}

/* Drain TIM4 overflows into g_ms. Call often so hold/idle match wall time
   even while shift_msb_first / ADC / EEPROM burn CPU. */
static void tick_service(void)
{
    while ((TIM4_SR & TIM4_SR_UIF) != 0u) {
        TIM4_SR = 0x00;
        g_ms++;
        /* Gap timing only — never send Modbus reply from inside a mux hold. */
        mb_tick_1ms();
        tach_poll();
    }
}

static void tach_poll(void)
{
    unsigned char lvl;

    if (g_tach_ready == 0u) {
        return;
    }
    /* Read only — do not RMW Port E during display bit-bang (starved UART). */
    lvl = (unsigned char)(((PE_IDR & 0x04u) != 0u) ? 1u : 0u);
    g_pe2_live = lvl;
    tach_on_pe2_level(lvl);
}

static void wait_1ms(void)
{
    unsigned int start;

    start = g_ms;
    tick_service();
    while ((unsigned int)(g_ms - start) < 1u) {
        tick_service();
        tach_poll(); /* finer than 1 ms while mux is holding a slot */
        /* FW437: do not ir_poll here — PE1 RMW mid-mux glitches PE0 and
           starts a dead np=1 capture before the real NEC leader. */
    }
}

/* LED-group pattern for mux_poll: full bits always; dim bits 1 of 4 visits. */
static unsigned char mux_led_pattern(void)
{
    unsigned char pat;

    pat = g_pat_led;
    if (g_pat_led_dim != 0u) {
        if ((g_mux_led_dim_phase & 3u) == 0u) {
            pat = (unsigned char)(pat | g_pat_led_dim);
        }
        g_mux_led_dim_phase = (unsigned char)(g_mux_led_dim_phase + 1u);
    }
    return pat;
}

/* Advance one display slot without blocking the caller long-term.
   Idle poll: 2 ms budget. During DE/TX or EEPROM: 1 ms budget.
   PE1 rise is PE1_RISE_SPINS either way. */
static void mux_poll(void)
{
    unsigned char pat;
    unsigned int need;
    unsigned int now;

    tick_service();
    now = g_ms;
    need = (g_busy_mux != 0u) ? 1u : 2u;
    if ((unsigned int)(now - g_mux_last_ms) < need) {
        return;
    }
    g_mux_last_ms = now;

    if (g_mux_slot == 0u) {
        pat = g_pat_d1;
    } else if (g_mux_slot == 1u) {
        pat = mux_led_pattern();
    } else {
        pat = g_pat_d2;
    }
    selects_off();
    shift_msb_first(pat);
    select_slot(g_mux_slot);
    g_mux_slot++;
    if (g_mux_slot > 2u) {
        g_mux_slot = 0u;
    }
}

/* ---- display ---- */

static void pe1_write(unsigned char one)
{
    volatile unsigned int spins;

    if (one != 0u) {
        BIT_SET(PE_ODR, 1u << 1);
        spins = PE1_RISE_SPINS;
        while (spins != 0u) {
            spins--;
            if ((spins & 0x3Fu) == 0u) {
                tick_service(); /* 1 ms tach poll lives here via tick_service */
            }
        }
    } else {
        BIT_CLR(PE_ODR, 1u << 1);
        pause_edges();
    }
}

static void clock_one_bit(void)
{
    pause_edges();
    BIT_SET(PD_ODR, 1u << 0);
    pause_edges();
    BIT_CLR(PD_ODR, 1u << 0);
    pause_edges();
}

static void shift_msb_first(unsigned char pattern)
{
    unsigned char mask;

#if SEGMENT_ACTIVE_LOW
    pattern = (unsigned char)~pattern;
#endif
    for (mask = 0x80u; mask != 0u; mask = (unsigned char)(mask >> 1)) {
        pe1_write((pattern & mask) != 0u ? 1u : 0u);
        clock_one_bit();
    }
    pe1_write(1u);
}

static void selects_off(void)
{
    BIT_SET(PG_ODR, 1u << 0);
    BIT_SET(PC_ODR, (1u << 6) | (1u << 7));
}

static void select_slot(unsigned char slot)
{
    selects_off();
    if (slot == SLOT_DIGIT_1) {
        BIT_CLR(PG_ODR, 1u << 0);
    } else if (slot == SLOT_LED_GROUP) {
        BIT_CLR(PC_ODR, 1u << 6);
    } else {
        BIT_CLR(PC_ODR, 1u << 7);
    }
}

/* (mux_poll is above wait_1ms; uses selects_off / shift / select_slot.) */

static void hold_select_low_1ms(void)
{
    wait_1ms();
}

/* Wait `counts` of TIM4 (ARR counts one millisecond). */
static void wait_tim4_counts(unsigned char counts)
{
    unsigned char start;
    unsigned char wrapped;
    unsigned int delta;

    if (counts == 0u) {
        counts = 1u;
    }
    tick_service();
    start = TIM4_CNTR;
    wrapped = 0u;
    for (;;) {
        unsigned char now;

        tick_service();
        tach_poll();
        now = TIM4_CNTR;
        if (now < start) {
            wrapped = 1u;
        }
        if (wrapped != 0u) {
            delta = (unsigned int)((unsigned int)(TIM4_ARR - start) + 1u)
                + (unsigned int)now;
        } else {
            delta = (unsigned int)(now - start);
        }
        if (delta >= (unsigned int)counts) {
            break;
        }
    }
}

static void wait_half_ms(void)
{
    wait_tim4_counts((unsigned char)((unsigned int)(TIM4_ARR + 1u) >> 1));
}

static void wait_quarter_ms(void)
{
    wait_tim4_counts((unsigned char)((unsigned int)(TIM4_ARR + 1u) >> 2));
}

/* LED slot: full-brightness bits for the 1 ms hold. Dim bits for the
   first ~0.25 ms (~1/4 of that hold), then full bits only. */
static void refresh_led_slot(void)
{
    unsigned char full;
    unsigned char with_dim;

    full = g_pat_led;
    with_dim = (unsigned char)(g_pat_led | g_pat_led_dim);

    selects_off();
    if (g_pat_led_dim == 0u) {
        shift_msb_first(full);
        select_slot(SLOT_LED_GROUP);
        hold_select_low_1ms();
        return;
    }

    shift_msb_first(with_dim);
    select_slot(SLOT_LED_GROUP);
    wait_quarter_ms();

    selects_off();
    shift_msb_first(full);
    select_slot(SLOT_LED_GROUP);
    wait_half_ms();
    wait_quarter_ms();
}

static void refresh_display(void)
{
    /* Three 1 ms slots. Leave the last select on until the next frame's
       first selects_off — a trailing blank made button/EEPROM work look
       like a full-panel flicker. */
    selects_off();
    shift_msb_first(g_pat_d1);
    select_slot(SLOT_DIGIT_1);
    hold_select_low_1ms();

    refresh_led_slot();

    selects_off();
    shift_msb_first(g_pat_d2);
    select_slot(SLOT_DIGIT_2);
    hold_select_low_1ms();
}

/* ---- GPIO / clock ---- */

static void outputs_safe(void)
{
    I2C_CR1 = 0x00;
    BEEP_CSR = 0x00;
    TIM1_CCER1 = 0x00;
    TIM1_CCER2 = 0x00;
    TIM1_BKR = 0x00;
    TIM2_CCER1 = 0x00;
    TIM2_CCER2 = 0x00;
    TIM3_CR1 = 0x00;
    TIM3_CCER1 = 0x00;
    TIM4_CR1 = 0x00;

    BIT_CLR(PA_ODR, (1u << 4) | (1u << 6));
    BIT_SET(PA_CR1, (1u << 4) | (1u << 6));
    BIT_SET(PA_DDR, (1u << 4) | (1u << 6));

    /* PB4 / pin 17 = RLY1 valve (off); PB7 / pin 14 = scope tick. */
    BIT_CLR(PB_ODR, (1u << 1) | (1u << 4) | (1u << 7));
    BIT_SET(PB_CR1, (1u << 1) | (1u << 4) | (1u << 7));
    BIT_SET(PB_CR2, 1u << 7);
    BIT_SET(PB_DDR, (1u << 1) | (1u << 4) | (1u << 7));

    /* PB5 SCL / PB6 SDA: released high (input + pull-up). */
    BIT_CLR(PB_DDR, (1u << 5) | (1u << 6));
    BIT_SET(PB_CR1, (1u << 5) | (1u << 6));
    BIT_CLR(PB_CR2, (1u << 5) | (1u << 6));

    BIT_SET(PC_ODR, (1u << 6) | (1u << 7));
    BIT_SET(PC_CR1, (1u << 6) | (1u << 7));
    BIT_SET(PC_CR2, (1u << 6) | (1u << 7));
    BIT_SET(PC_DDR, (1u << 6) | (1u << 7));

    BIT_CLR(PD_ODR, (1u << 0) | (1u << 3) | (1u << 4) | (1u << 7));
    BIT_SET(PD_ODR, 1u << 2);
    BIT_SET(PD_CR1, (1u << 0) | (1u << 2) | (1u << 3) | (1u << 4) | (1u << 5) | (1u << 7));
    BIT_SET(PD_CR2, 1u << 0);
    BIT_SET(PD_DDR, (1u << 0) | (1u << 2) | (1u << 3) | (1u << 4) | (1u << 5) | (1u << 7));
    BIT_CLR(PD_DDR, 1u << 6);
    BIT_SET(PD_CR1, 1u << 6);
    BIT_CLR(PD_CR2, 1u << 6);

    BIT_SET(PE_ODR, 1u << 1);
    BIT_CLR(PE_CR1, 1u << 1);
    BIT_CLR(PE_CR2, 1u << 1);
    BIT_SET(PE_DDR, 1u << 1);

    BIT_SET(PG_ODR, 1u << 0);
    BIT_CLR(PG_ODR, 1u << 1);
    BIT_SET(PG_CR1, (1u << 0) | (1u << 1));
    BIT_SET(PG_CR2, 1u << 0);
    BIT_SET(PG_DDR, (1u << 0) | (1u << 1));
}

static void clock_init(void)
{
    unsigned int guard;

    g_clk_hse = 0u;
    CLK_ICKR = (unsigned char)(CLK_ICKR | CLK_ICKR_HSIEN);
    CLK_ECKR = (unsigned char)(CLK_ECKR | CLK_ECKR_HSEEN);
    guard = 60000u;
    while ((CLK_ECKR & CLK_ECKR_HSERDY) == 0u) {
        if (guard == 0u) {
            break;
        }
        guard--;
    }

    CLK_CKDIVR = 0x00;
    if (guard != 0u) {
        CLK_SWR = CLK_SOURCE_HSE;
        CLK_SWCR = (unsigned char)(CLK_SWCR | CLK_SWCR_SWEN);
        guard = 60000u;
        while ((CLK_SWCR & CLK_SWCR_SWBSY) != 0u) {
            if (guard == 0u) {
                break;
            }
            guard--;
        }
        if (CLK_CMSR == CLK_SOURCE_HSE) {
            g_clk_hse = 1u;
        }
    }

    if (g_clk_hse == 0u) {
        CLK_SWR = CLK_SOURCE_HSI;
        CLK_SWCR = (unsigned char)(CLK_SWCR | CLK_SWCR_SWEN);
        CLK_ECKR = (unsigned char)(CLK_ECKR & (unsigned char)~CLK_ECKR_HSEEN);
    }

    CLK_PCKENR1 = 0xFF;
    CLK_PCKENR2 = (unsigned char)(CLK_PCKENR2 | CLK_PCKENR2_ADC);
}

static void spin_delay(unsigned int loops)
{
    while (loops != 0u) {
        volatile unsigned char inner;

        inner = 200u;
        while (inner != 0u) {
            inner--;
        }
        loops--;
    }
}

static void pb7_earliest_blink(void)
{
    unsigned char n;

    BIT_CLR(PB_ODR, 1u << 7);
    BIT_SET(PB_CR1, 1u << 7);
    BIT_SET(PB_DDR, 1u << 7);

    for (n = 0u; n < 6u; n++) {
        BIT_SET(PB_ODR, 1u << 7);
        spin_delay(80u);
        BIT_CLR(PB_ODR, 1u << 7);
        spin_delay(80u);
    }
}

/* ---- Optional soft-UART TX on PB7 / package pin 14 (28504=2) ----
   Idle high, 9600 8N1, TX only. Clip USB-TTL RX to PB7 / pin 14,
   GND to PROG1 GND. ST-LINK V2 SWIM cannot carry printf text.
   IRQs off for one byte (~1 ms) — rare (why-code changes only). */

static void dbg_uart_idle_high(void)
{
    BIT_SET(PB_CR1, 1u << 7);
    BIT_SET(PB_DDR, 1u << 7);
    BIT_SET(PB_ODR, 1u << 7); /* UART idle = high */
}

/* ~104 µs bit time @ HSE 11.0592 MHz (9600 baud). Tune on spare if needed. */
static void dbg_bit_delay(void)
{
    unsigned char i;

    for (i = 0u; i < 96u; i++) {
        __asm__("nop");
    }
}

static void dbg_putc(unsigned char c)
{
    unsigned char bit;
    unsigned char b;

    __asm__("sim"); /* mask IRQs for clean bit timing */
    BIT_CLR(PB_ODR, 1u << 7); /* start bit */
    dbg_bit_delay();
    b = c;
    for (bit = 0u; bit < 8u; bit++) {
        if ((b & 1u) != 0u) {
            BIT_SET(PB_ODR, 1u << 7);
        } else {
            BIT_CLR(PB_ODR, 1u << 7);
        }
        b = (unsigned char)(b >> 1);
        dbg_bit_delay();
    }
    BIT_SET(PB_ODR, 1u << 7); /* stop bit */
    dbg_bit_delay();
    __asm__("rim");
}

static void dbg_put_hex2(unsigned char v)
{
    unsigned char n;

    n = (unsigned char)((v >> 4) & 0x0Fu);
    dbg_putc((unsigned char)((n < 10u) ? ('0' + n) : ('A' + (n - 10u))));
    n = (unsigned char)(v & 0x0Fu);
    dbg_putc((unsigned char)((n < 10u) ? ('0' + n) : ('A' + (n - 10u))));
}

/* One short line: "Vww Fff\r\n" (why codes as 2-digit hex). */
static void dbg_emit_why(unsigned char vw, unsigned char fw)
{
    dbg_putc('V');
    dbg_put_hex2(vw);
    dbg_putc(' ');
    dbg_putc('F');
    dbg_put_hex2(fw);
    dbg_putc('\r');
    dbg_putc('\n');
}

static unsigned char dbg_fan_why_live(void)
{
    unsigned char fw;

    fw = g_ctrl.fan_why;
    if (g_fan_e0 != 0u) {
        fw = CTRL_FW_OFF_E0;
    }
    return fw;
}

/* Push why-code changes into Modbus ring; optionally TX on PB7. */
static void dbg_trace_control(void)
{
    unsigned char vw;
    unsigned char fw;

    vw = g_ctrl.valve_why;
    fw = dbg_fan_why_live();
    if (g_dbg_have_last != 0u && vw == g_dbg_last_vw && fw == g_dbg_last_fw) {
        return;
    }
    g_dbg_last_vw = vw;
    g_dbg_last_fw = fw;
    g_dbg_have_last = 1u;

    g_dbg_ring[g_dbg_ring_i] = (unsigned int)vw | ((unsigned int)fw << 8);
    g_dbg_ring_i = (unsigned char)((g_dbg_ring_i + 1u) % DBG_RING_N);
    if (g_dbg_seq < 65535u) {
        g_dbg_seq++;
    }

    if (g_verbosity >= DBG_UART_VERB) {
        dbg_emit_why(vw, fw);
    }
}

static void iwdg_refresh(void)
{
    IWDG_KR = IWDG_KEY_REFRESH;
}

/* Longest timeout: /256 and reload 255. About 1.02 s at 128 kHz, 0.87 s at 150 kHz. */
static void iwdg_start(void)
{
    IWDG_KR = IWDG_KEY_ENABLE;
    IWDG_KR = IWDG_KEY_ACCESS;
    IWDG_PR = IWDG_PR_DIV256;
    IWDG_RLR = 0xFFu;
    iwdg_refresh();
}

unsigned char __sdcc_external_startup(void)
{
    /* Start before the 485 ms PB7 blink. A hardware watchdog defaults to about 16 ms. */
    iwdg_start();
    pb7_earliest_blink();
    outputs_safe();
    iwdg_refresh();
    return 0;
}

/* ---- AT24C02 bit-bang (PB5 SCL, PB6 SDA, addr 0x50) ----
   1-byte word address, 8-byte pages. WP tied low on board. */

static void ee_scl_hi(void)
{
    BIT_CLR(PB_DDR, 1u << 5);
}

static void ee_scl_lo(void)
{
    BIT_CLR(PB_ODR, 1u << 5);
    BIT_SET(PB_DDR, 1u << 5);
}

static void ee_sda_hi(void)
{
    BIT_CLR(PB_DDR, 1u << 6);
}

static void ee_sda_lo(void)
{
    BIT_CLR(PB_ODR, 1u << 6);
    BIT_SET(PB_DDR, 1u << 6);
}

static unsigned char ee_sda_read(void)
{
    BIT_CLR(PB_DDR, 1u << 6);
    return ((PB_IDR & (1u << 6)) != 0u) ? 1u : 0u;
}

/* Bit-time delay — no mux here (keep SCL edges clean). */
static void ee_bit_delay(void)
{
    spin_n(60u);
}

static void ee_start(void)
{
    ee_sda_hi();
    ee_scl_hi();
    ee_bit_delay();
    ee_sda_lo();
    ee_bit_delay();
    ee_scl_lo();
}

static void ee_stop(void)
{
    ee_sda_lo();
    ee_bit_delay();
    ee_scl_hi();
    ee_bit_delay();
    ee_sda_hi();
    ee_bit_delay();
}

/* SCL is already low. Count the millisecond timer on every bit: a read
   does not run the display mux, and one bit delay is longer than 1 ms, so
   without this the slice limit never sees 150 ms and a 40-byte read stays
   inside one pump. Advance the display only while a save or TX owns the mux.
   Do not call from ee_bit_delay — a shift there stretches SCL. */
static void ee_mux_if_busy(void)
{
    tick_service();
    if (g_busy_mux != 0u) {
        mux_poll();
    }
}

static unsigned char ee_write_byte(unsigned char b)
{
    unsigned char i;
    unsigned char ack;

    for (i = 0u; i < 8u; i++) {
        if ((b & 0x80u) != 0u) {
            ee_sda_hi();
        } else {
            ee_sda_lo();
        }
        ee_bit_delay();
        ee_scl_hi();
        ee_bit_delay();
        ee_scl_lo();
        ee_mux_if_busy();
        b = (unsigned char)(b << 1);
    }
    ee_sda_hi();
    ee_bit_delay();
    ee_scl_hi();
    ee_bit_delay();
    ack = ee_sda_read() ? 0u : 1u;
    ee_scl_lo();
    ee_mux_if_busy();
    return ack;
}

static unsigned char ee_read_byte(unsigned char do_ack)
{
    unsigned char i;
    unsigned char b;

    b = 0u;
    ee_sda_hi();
    for (i = 0u; i < 8u; i++) {
        b = (unsigned char)(b << 1);
        ee_bit_delay();
        ee_scl_hi();
        ee_bit_delay();
        if (ee_sda_read() != 0u) {
            b = (unsigned char)(b | 1u);
        }
        ee_scl_lo();
        ee_mux_if_busy();
    }
    if (do_ack != 0u) {
        ee_sda_lo();
    } else {
        ee_sda_hi();
    }
    ee_bit_delay();
    ee_scl_hi();
    ee_bit_delay();
    ee_scl_lo();
    ee_mux_if_busy();
    ee_sda_hi();
    return b;
}

/* One ready probe. The caller retries across main-loop slices. */
static unsigned char ee_probe_ready(void)
{
    mux_poll();
    ee_start();
    if (ee_write_byte((unsigned char)(EE_ADDR_7BIT << 1)) != 0u) {
        ee_stop();
        return 1u;
    }
    ee_stop();
    spin_n(80u);
    return 0u;
}

#define EE_JOB_NONE  0u
#define EE_JOB_READ  1u
#define EE_JOB_SAVE  2u

#define EE_OP_SET_LOAD  1u
#define EE_OP_SET_SAVE  2u
#define EE_OP_FAN_LOAD  3u
#define EE_OP_FAN_SAVE  4u
#define EE_OP_GAP_LOAD  5u
#define EE_OP_GAP_SAVE  6u
#define EE_OP_CLI_LOAD  7u
#define EE_OP_CLI_SAVE  8u
#define EE_OP_WD_LOAD   9u
#define EE_OP_WD_SAVE  10u

#define EE_PH_READY  0u
#define EE_PH_XFER   1u
#define EE_PH_VERIFY 2u

static unsigned char g_ee_job;
static unsigned char g_ee_op;
static unsigned char g_ee_phase;
static unsigned char g_ee_job_addr;
static unsigned char g_ee_job_len;
static unsigned char g_ee_job_off;
static unsigned char g_ee_page_left;
static unsigned char g_ee_probes;
static unsigned char g_ee_job_ok;
static unsigned char g_ee_save_written;
static unsigned char g_ee_buf[SETTINGS_BLOB_LEN];
static unsigned char g_ee_verify[SETTINGS_BLOB_LEN];

static void ee_job_finished(void);

static void ee_job_fail(unsigned char err)
{
    g_ee_err = err;
    g_ee_job_ok = 0u;
    g_ee_job = EE_JOB_NONE;
    g_busy_mux = 0u;
    ee_job_finished();
}

static void ee_start_read(unsigned char op, unsigned char addr, unsigned char len)
{
    g_ee_op = op;
    g_ee_job = EE_JOB_READ;
    g_ee_phase = EE_PH_READY;
    g_ee_job_addr = addr;
    g_ee_job_len = len;
    g_ee_job_off = 0u;
    g_ee_probes = 0u;
    g_ee_job_ok = 0u;
    g_ee_err = EE_ERR_NONE;
}

static void ee_start_save(unsigned char op, unsigned char addr, unsigned char len)
{
    g_ee_op = op;
    g_ee_job = EE_JOB_SAVE;
    g_ee_phase = EE_PH_READY;
    g_ee_job_addr = addr;
    g_ee_job_len = len;
    g_ee_job_off = 0u;
    g_ee_page_left = 0u;
    g_ee_probes = 0u;
    g_ee_job_ok = 0u;
    g_ee_save_written = 0u;
    g_ee_err = EE_ERR_NONE;
    g_busy_mux = 1u;
}

/* Advance the external EEPROM for at most budget_ms. Returns when the slice ends. */
static void ee_pump(unsigned char budget_ms)
{
    unsigned int start;

    if (g_ee_job == EE_JOB_NONE) {
        return;
    }
    tick_service();
    start = g_ms;
    while (g_ee_job != EE_JOB_NONE) {
        if (g_ee_phase == EE_PH_READY) {
            if (ee_probe_ready() != 0u) {
                g_ee_probes = 0u;
                g_ee_job_off = 0u;
                g_ee_page_left = 0u;
                if (g_ee_job == EE_JOB_SAVE && g_ee_save_written != 0u) {
                    g_ee_phase = EE_PH_VERIFY;
                } else {
                    g_ee_phase = EE_PH_XFER;
                }
            } else {
                if (g_ee_probes < 255u) {
                    g_ee_probes++;
                }
                if (g_ee_probes >= EE_READY_PROBES) {
                    ee_job_fail(EE_ERR_READY);
                    return;
                }
            }
        } else if (g_ee_job == EE_JOB_READ || g_ee_phase == EE_PH_VERIFY) {
            unsigned char *dst;

            dst = (g_ee_phase == EE_PH_VERIFY) ? g_ee_verify : g_ee_buf;
            if (g_ee_job_off == 0u) {
                ee_start();
                if (ee_write_byte((unsigned char)(EE_ADDR_7BIT << 1)) == 0u
                    || ee_write_byte(g_ee_job_addr) == 0u) {
                    ee_stop();
                    ee_job_fail(EE_ERR_ADDR_NACK);
                    return;
                }
                ee_start();
                if (ee_write_byte((unsigned char)((EE_ADDR_7BIT << 1) | 1u)) == 0u) {
                    ee_stop();
                    ee_job_fail(EE_ERR_ADDR_NACK);
                    return;
                }
            }
            if (g_ee_job_off < g_ee_job_len) {
                dst[g_ee_job_off] = ee_read_byte(
                    (unsigned char)(((unsigned char)(g_ee_job_off + 1u) < g_ee_job_len)
                                    ? 1u : 0u));
                g_ee_job_off++;
                mux_poll();
            }
            if (g_ee_job_off >= g_ee_job_len) {
                ee_stop();
                g_ee_job_ok = 1u;
                g_ee_job = EE_JOB_NONE;
                g_busy_mux = 0u;
                ee_job_finished();
                return;
            }
        } else {
            /* Write the next payload byte, opening a page when needed. */
            if (g_ee_page_left == 0u) {
                unsigned char a;

                a = (unsigned char)(g_ee_job_addr + g_ee_job_off);
                g_ee_page_left = (unsigned char)(EE_PAGE_SIZE - (a % EE_PAGE_SIZE));
                if (g_ee_page_left > (unsigned char)(g_ee_job_len - g_ee_job_off)) {
                    g_ee_page_left = (unsigned char)(g_ee_job_len - g_ee_job_off);
                }
                ee_start();
                if (ee_write_byte((unsigned char)(EE_ADDR_7BIT << 1)) == 0u
                    || ee_write_byte(a) == 0u) {
                    ee_stop();
                    ee_job_fail(EE_ERR_ADDR_NACK);
                    return;
                }
            }
            if (ee_write_byte(g_ee_buf[g_ee_job_off]) == 0u) {
                ee_stop();
                ee_job_fail(EE_ERR_DATA_NACK);
                return;
            }
            mux_poll();
            g_ee_job_off++;
            g_ee_page_left--;
            if (g_ee_page_left == 0u) {
                ee_stop();
                g_ee_writes++;
                mux_poll();
                if (g_ee_job_off >= g_ee_job_len) {
                    g_ee_save_written = 1u;
                }
                g_ee_phase = EE_PH_READY;
            }
        }
        tick_service();
        if ((unsigned int)(g_ms - start) >= (unsigned int)budget_ms) {
            return;
        }
    }
}

/* ---- settings (packed EEPROM image; v3=32 B, v4=40 B) ---- */

static unsigned int blob_checksum_n(const unsigned char *b, unsigned char n)
{
    unsigned int sum;
    unsigned char i;

    sum = 0u;
    for (i = 0u; i < n; i++) {
        sum = (unsigned int)(sum + b[i]);
    }
    return sum;
}

static void settings_pack(unsigned char *b, const settings_t *s)
{
    unsigned char i;
    unsigned int sum;

    for (i = 0u; i < SETTINGS_BLOB_LEN; i++) {
        b[i] = 0u;
    }
    b[SET_OFF_MAGIC] = SETTINGS_MAGIC;
    b[SET_OFF_VERSION] = SETTINGS_VERSION_V4;
    b[SET_OFF_ON] = s->on_off;
    b[SET_OFF_MODE] = s->mode;
    b[SET_OFF_FAN] = s->fan;
    b[SET_OFF_SP_HI] = s->sp_hi_f;
    b[SET_OFF_SP_LO] = s->sp_lo_f;
    b[SET_OFF_COOL] = s->cool_sp_f;
    b[SET_OFF_HEAT] = s->heat_sp_f;
    b[SET_OFF_COMFORT] = s->comfort_floor;
    b[SET_OFF_COOL_STOP] = s->cool_stop;
    b[SET_OFF_ULTRA] = s->ultra_low;
    b[SET_OFF_VALVE] = s->valve_fitted;
    b[SET_OFF_UNITS] = s->units_f;
    b[SET_OFF_ADDR] = s->mb_addr;
    b[SET_OFF_ROOM_SRC] = s->room_src;
    b[SET_OFF_HUMID] = s->humid_tgt;
    b[SET_OFF_FAN_MIN_LO] = (unsigned char)(s->fan_min_rpm & 0xFFu);
    b[SET_OFF_FAN_MIN_HI] = (unsigned char)(s->fan_min_rpm >> 8);
    b[SET_OFF_FAN_MAX_LO] = (unsigned char)(s->fan_max_rpm & 0xFFu);
    b[SET_OFF_FAN_MAX_HI] = (unsigned char)(s->fan_max_rpm >> 8);
    b[SET_OFF_CUSTOM_LO] = (unsigned char)(s->custom_rpm & 0xFFu);
    b[SET_OFF_CUSTOM_HI] = (unsigned char)(s->custom_rpm >> 8);
    b[SET_OFF_MB_TEMP_F] = s->mb_temp_f;
    b[SET_OFF_IR_POWER] = s->ir_power;
    b[SET_OFF_IR_MODE] = s->ir_mode;
    b[SET_OFF_IR_FAN] = s->ir_fan;
    b[SET_OFF_IR_UP] = s->ir_up;
    b[SET_OFF_IR_DOWN] = s->ir_down;
    b[SET_OFF_IR_MAGIC] = (unsigned char)(
        ((s->ir_map_ok != 0u) ? SET_IR_MAGIC : 0u)
        | ((s->ir_lockout != 0u) ? SET_IR_LOCK_BIT : 0u));
    b[SET_OFF_IR_REMOTE_F] = s->ir_remote_f;
    sum = blob_checksum_n(b, SETTINGS_SUM_LEN);
    b[SET_OFF_SUM_LO] = (unsigned char)(sum & 0xFFu);
    b[SET_OFF_SUM_HI] = (unsigned char)(sum >> 8);
}

static unsigned char settings_unpack(settings_t *s, const unsigned char *b)
{
    unsigned int sum;
    unsigned int got;
    unsigned char ver;

    if (b[SET_OFF_MAGIC] != SETTINGS_MAGIC) {
        return 0u;
    }
    ver = b[SET_OFF_VERSION];
    if (ver == SETTINGS_VERSION_V3) {
        sum = blob_checksum_n(b, SETTINGS_SUM_LEN_V3);
        got = (unsigned int)b[SET_OFF_SUM_LO_V3]
            | ((unsigned int)b[SET_OFF_SUM_HI_V3] << 8);
    } else if (ver == SETTINGS_VERSION_V4) {
        sum = blob_checksum_n(b, SETTINGS_SUM_LEN);
        got = (unsigned int)b[SET_OFF_SUM_LO]
            | ((unsigned int)b[SET_OFF_SUM_HI] << 8);
    } else {
        return 0u;
    }
    if (sum != got) {
        return 0u;
    }
    if (b[SET_OFF_ADDR] < 1u || b[SET_OFF_ADDR] > 99u) {
        return 0u;
    }

    s->on_off = (b[SET_OFF_ON] != 0u) ? 1u : 0u;
    s->mode = b[SET_OFF_MODE];
    if (s->mode > 4u) {
        s->mode = 1u;
    }
    s->fan = b[SET_OFF_FAN];
    s->sp_hi_f = b[SET_OFF_SP_HI];
    s->sp_lo_f = b[SET_OFF_SP_LO];
    s->cool_sp_f = b[SET_OFF_COOL];
    s->heat_sp_f = b[SET_OFF_HEAT];
    s->comfort_floor = b[SET_OFF_COMFORT];
    s->cool_stop = b[SET_OFF_COOL_STOP];
    s->ultra_low = b[SET_OFF_ULTRA];
    s->valve_fitted = b[SET_OFF_VALVE];
    s->units_f = b[SET_OFF_UNITS];
    s->mb_addr = b[SET_OFF_ADDR];
    s->room_src = b[SET_OFF_ROOM_SRC];
    s->humid_tgt = b[SET_OFF_HUMID];
    s->fan_min_rpm = (unsigned int)b[SET_OFF_FAN_MIN_LO]
                   | ((unsigned int)b[SET_OFF_FAN_MIN_HI] << 8);
    s->fan_max_rpm = (unsigned int)b[SET_OFF_FAN_MAX_LO]
                   | ((unsigned int)b[SET_OFF_FAN_MAX_HI] << 8);
    s->custom_rpm = (unsigned int)b[SET_OFF_CUSTOM_LO]
                  | ((unsigned int)b[SET_OFF_CUSTOM_HI] << 8);
    s->mb_temp_f = b[SET_OFF_MB_TEMP_F];
    /* IR map + lockout share byte 29; older blobs have 0s there. */
    s->ir_lockout = ((b[SET_OFF_IR_MAGIC] & SET_IR_LOCK_BIT) != 0u) ? 1u : 0u;
    if ((b[SET_OFF_IR_MAGIC] & SET_IR_MAGIC) == SET_IR_MAGIC) {
        s->ir_power = b[SET_OFF_IR_POWER];
        s->ir_mode = b[SET_OFF_IR_MODE];
        s->ir_fan = b[SET_OFF_IR_FAN];
        s->ir_up = b[SET_OFF_IR_UP];
        s->ir_down = b[SET_OFF_IR_DOWN];
        s->ir_map_ok = 1u;
    } else {
        s->ir_power = IR_DEF_POWER;
        s->ir_mode = IR_DEF_MODE;
        s->ir_fan = IR_DEF_FAN;
        s->ir_up = IR_DEF_UP;
        s->ir_down = IR_DEF_DOWN;
        s->ir_map_ok = 0u;
    }
    /* v4: inferred remote UI °F; v3 / garbage → unknown (0). */
    if (ver == SETTINGS_VERSION_V4) {
        s->ir_remote_f = b[SET_OFF_IR_REMOTE_F];
    } else {
        s->ir_remote_f = 0u;
    }
    return 1u;
}

static void settings_defaults(settings_t *s)
{
    s->on_off = 1u;
    s->mode = 1u;
    s->fan = 6u;
    s->sp_hi_f = 86u;
    s->sp_lo_f = 46u;
    s->cool_sp_f = 78u;
    s->heat_sp_f = 68u;
    s->comfort_floor = 0u;
    s->cool_stop = 1u;
    s->ultra_low = 1u;
    s->valve_fitted = 1u;
    s->units_f = 1u;
    s->mb_addr = MB_SLAVE_ADDR_DEFAULT;
    s->room_src = 0u;
    s->humid_tgt = 50u;
    s->fan_min_rpm = 500u;
    s->fan_max_rpm = 1600u;
    s->custom_rpm = 800u;
    s->mb_temp_f = 1u;
    s->ir_power = IR_DEF_POWER;
    s->ir_mode = IR_DEF_MODE;
    s->ir_fan = IR_DEF_FAN;
    s->ir_up = IR_DEF_UP;
    s->ir_down = IR_DEF_DOWN;
    s->ir_map_ok = 0u;
    s->ir_lockout = 0u; /* remote enabled; panel never locked */
    s->ir_remote_f = 0u; /* unknown until IR press history */
}

static void settings_save(void);

static void settings_load(void)
{
    if (g_ee_job != EE_JOB_NONE) {
        g_set_reload = 1u;
        return;
    }
    g_set_reload = 0u;
    ee_start_read(EE_OP_SET_LOAD, SETTINGS_EE_ADDR, SETTINGS_BLOB_LEN);
}

static void settings_save(void)
{
    if (g_ee_job != EE_JOB_NONE) {
        settings_mark_dirty();
        return;
    }
    settings_pack(g_ee_buf, &g_set);
    ee_start_save(EE_OP_SET_SAVE, SETTINGS_EE_ADDR, SETTINGS_BLOB_LEN);
}

static void settings_mark_dirty(void)
{
    g_set_dirty = 1u;
}

static void fan_seed_defaults(void)
{
    g_fan_seed_ultra = FAN_SEED_ULTRA_DEF;
    g_fan_seed_low = FAN_SEED_LOW_DEF;
    g_fan_seed_med = FAN_SEED_MED_DEF;
    g_fan_seed_high = FAN_SEED_HIGH_DEF;
}

static void fan_tune_defaults(void)
{
    g_fan_kp_x100 = FAN_KP_X100_DEF;
    g_fan_ki_div = FAN_KI_DIV_DEF;
    g_fan_err_dead = FAN_ERR_DEAD_DEF;
    g_fan_loop_ms = FAN_LOOP_MS_DEF;
    g_fan_duty_min = FAN_DUTY_MIN_DEF;
    g_fan_tach_avg_n = TACH_AVG_N_DEF;
    g_fan_slew_t = FAN_SLEW_T_DEF;
    fan_seed_defaults();
}

static unsigned char fan_seed_in_range(unsigned int ultra, unsigned int low,
                                      unsigned int med, unsigned int high)
{
    if (ultra > 1000u || low > 1000u || med > 1000u || high > 1000u) {
        return 0u;
    }
    return 1u;
}

static unsigned char fan_tune_in_range(unsigned int kp, unsigned int ki,
                                      unsigned int dead, unsigned int loop_ms,
                                      unsigned int duty_min, unsigned int avg_n,
                                      unsigned int slew)
{
    if (kp > 2000u) {
        return 0u;
    }
    if (ki > 4096u) {
        return 0u;
    }
    if (dead > 500u) {
        return 0u;
    }
    if (loop_ms < 20u || loop_ms > 2000u) {
        return 0u;
    }
    if (duty_min > 500u) {
        return 0u;
    }
    if (avg_n < 1u || avg_n > 16u) {
        return 0u;
    }
    if (slew > 500u) {
        return 0u;
    }
    return 1u;
}

static void fan_tune_pack(unsigned char *b)
{
    unsigned char i;
    unsigned int sum;

    for (i = 0u; i < FAN_TUNE_LEN; i++) {
        b[i] = 0u;
    }
    b[0] = FAN_TUNE_MAGIC;
    b[1] = FAN_TUNE_VER;
    b[2] = (unsigned char)(g_fan_kp_x100 & 0xFFu);
    b[3] = (unsigned char)(g_fan_kp_x100 >> 8);
    b[4] = (unsigned char)(g_fan_ki_div & 0xFFu);
    b[5] = (unsigned char)(g_fan_ki_div >> 8);
    b[6] = (unsigned char)(g_fan_err_dead & 0xFFu);
    b[7] = (unsigned char)(g_fan_err_dead >> 8);
    b[8] = (unsigned char)(g_fan_loop_ms & 0xFFu);
    b[9] = (unsigned char)(g_fan_loop_ms >> 8);
    b[10] = (unsigned char)(g_fan_duty_min & 0xFFu);
    b[11] = (unsigned char)(g_fan_duty_min >> 8);
    b[12] = g_fan_tach_avg_n;
    b[13] = (unsigned char)(g_fan_slew_t & 0xFFu);
    b[14] = (unsigned char)(g_fan_slew_t >> 8);
    b[15] = (unsigned char)(g_fan_seed_ultra & 0xFFu);
    b[16] = (unsigned char)(g_fan_seed_ultra >> 8);
    b[17] = (unsigned char)(g_fan_seed_low & 0xFFu);
    b[18] = (unsigned char)(g_fan_seed_low >> 8);
    b[19] = (unsigned char)(g_fan_seed_med & 0xFFu);
    b[20] = (unsigned char)(g_fan_seed_med >> 8);
    b[21] = (unsigned char)(g_fan_seed_high & 0xFFu);
    b[22] = (unsigned char)(g_fan_seed_high >> 8);
    sum = blob_checksum_n(b, 23u);
    b[23] = (unsigned char)(sum & 0xFFu);
}

static unsigned char fan_tune_unpack(const unsigned char *b)
{
    unsigned int kp;
    unsigned int ki;
    unsigned int dead;
    unsigned int loop_ms;
    unsigned int duty_min;
    unsigned int avg_n;
    unsigned int slew;
    unsigned int ultra;
    unsigned int low;
    unsigned int med;
    unsigned int high;
    unsigned int sum;
    unsigned char ver;

    if (b[0] != FAN_TUNE_MAGIC) {
        return 0u;
    }
    ver = b[1];
    if (ver == FAN_TUNE_VER_V1) {
        sum = blob_checksum_n(b, 15u);
        if (b[15] != (unsigned char)(sum & 0xFFu)) {
            return 0u;
        }
    } else if (ver == FAN_TUNE_VER) {
        sum = blob_checksum_n(b, 23u);
        if (b[23] != (unsigned char)(sum & 0xFFu)) {
            return 0u;
        }
    } else {
        return 0u;
    }
    kp = (unsigned int)b[2] | ((unsigned int)b[3] << 8);
    ki = (unsigned int)b[4] | ((unsigned int)b[5] << 8);
    dead = (unsigned int)b[6] | ((unsigned int)b[7] << 8);
    loop_ms = (unsigned int)b[8] | ((unsigned int)b[9] << 8);
    duty_min = (unsigned int)b[10] | ((unsigned int)b[11] << 8);
    avg_n = (unsigned int)b[12];
    slew = (unsigned int)b[13] | ((unsigned int)b[14] << 8);
    if (fan_tune_in_range(kp, ki, dead, loop_ms, duty_min, avg_n, slew) == 0u) {
        return 0u;
    }
    g_fan_kp_x100 = kp;
    g_fan_ki_div = ki;
    g_fan_err_dead = dead;
    g_fan_loop_ms = loop_ms;
    g_fan_duty_min = duty_min;
    g_fan_tach_avg_n = (unsigned char)avg_n;
    g_fan_slew_t = slew;
    if (ver == FAN_TUNE_VER) {
        ultra = (unsigned int)b[15] | ((unsigned int)b[16] << 8);
        low = (unsigned int)b[17] | ((unsigned int)b[18] << 8);
        med = (unsigned int)b[19] | ((unsigned int)b[20] << 8);
        high = (unsigned int)b[21] | ((unsigned int)b[22] << 8);
        if (fan_seed_in_range(ultra, low, med, high) == 0u) {
            return 0u;
        }
        g_fan_seed_ultra = ultra;
        g_fan_seed_low = low;
        g_fan_seed_med = med;
        g_fan_seed_high = high;
    } else {
        /* FW481 blob has no seeds. Keep the measured defaults and rewrite. */
        fan_tune_mark_dirty();
    }
    return 1u;
}

static void fan_tune_load(void)
{
    fan_tune_defaults();
    ee_start_read(EE_OP_FAN_LOAD, FAN_TUNE_EE_ADDR, FAN_TUNE_LEN);
}

static void fan_tune_save(void)
{
    if (g_ee_job != EE_JOB_NONE) {
        fan_tune_mark_dirty();
        return;
    }
    fan_tune_pack(g_ee_buf);
    ee_start_save(EE_OP_FAN_SAVE, FAN_TUNE_EE_ADDR, FAN_TUNE_LEN);
}

static void fan_tune_mark_dirty(void)
{
    g_fan_tune_dirty = 1u;
}

static void gap_load(void)
{
    /* valve_init already copied the firmware defaults. A missing or
       damaged blob leaves those defaults in place. */
    ee_start_read(EE_OP_GAP_LOAD, GAP_EE_ADDR, GAP_LEN);
}

static void gap_save(void)
{
    if (g_ee_job != EE_JOB_NONE) {
        gap_mark_dirty();
        return;
    }
    gap_blob_pack(g_ee_buf, g_open_thresh_tf, g_close_thresh_tf);
    ee_start_save(EE_OP_GAP_SAVE, GAP_EE_ADDR, GAP_LEN);
}

static void gap_mark_dirty(void)
{
    g_gap_dirty = 1u;
}

static void climate_from_ram(climate_saved_t *v)
{
    v->kp_x100 = g_kp_x100;
    v->ti_s = g_ti_s;
    v->td_s = g_td_s;
    v->pid_interval_s = g_pid_interval_s;
    v->close_delay_s = g_close_delay_s;
    v->min_on_s = g_valve_min_on_s;
    v->min_off_s = g_valve_min_off_s;
    v->humid_band = g_humid_band;
    v->dehum_floor_f = g_dehum_floor_f;
    v->gain_ref_f = g_gain_ref_f;
    v->coil_on_f = g_coil_on_f;
    v->coil_off_f = g_coil_off_f;
    v->dew_margin_tf = g_dew_margin_tf;
    v->fan_min_run_s = g_fan_min_run_s;
    v->dht_pin = g_dht_pin;
}

static void climate_to_ram(const climate_saved_t *v)
{
    g_kp_x100 = v->kp_x100;
    g_ti_s = v->ti_s;
    g_td_s = v->td_s;
    g_pid_interval_s = v->pid_interval_s;
    g_close_delay_s = v->close_delay_s;
    g_valve_min_on_s = v->min_on_s;
    g_valve_min_off_s = v->min_off_s;
    g_humid_band = v->humid_band;
    g_dehum_floor_f = v->dehum_floor_f;
    g_gain_ref_f = v->gain_ref_f;
    g_coil_on_f = v->coil_on_f;
    g_coil_off_f = v->coil_off_f;
    g_dew_margin_tf = v->dew_margin_tf;
    g_fan_min_run_s = v->fan_min_run_s;
    g_dht_pin = v->dht_pin;
}

static void climate_load(void)
{
    /* valve_init already copied the firmware defaults, including 300 s
       for 28411 and 28412. A missing or damaged blob leaves those. */
    ee_start_read(EE_OP_CLI_LOAD, CLIMATE_EE_ADDR, CLIMATE_LEN);
}

static void climate_save(void)
{
    climate_saved_t ram;

    if (g_ee_job != EE_JOB_NONE) {
        climate_mark_dirty();
        return;
    }
    climate_from_ram(&ram);
    climate_blob_pack(g_ee_buf, &ram);
    ee_start_save(EE_OP_CLI_SAVE, CLIMATE_EE_ADDR, CLIMATE_LEN);
}

static unsigned char ee_verify_match(unsigned char len)
{
    unsigned char i;

    for (i = 0u; i < len; i++) {
        if (g_ee_verify[i] != g_ee_buf[i]) {
            return 0u;
        }
    }
    return 1u;
}

static void ee_job_finished(void)
{
    unsigned int open_tf;
    unsigned int close_tf;
    climate_saved_t saved;
    unsigned int sum;

    if (g_ee_op == EE_OP_SET_LOAD) {
        if (g_ee_job_ok != 0u && settings_unpack(&g_set, g_ee_buf) != 0u) {
            g_ee_load = 0u;
        } else {
            g_ee_err = EE_ERR_LOAD_BAD;
            g_ee_load = 1u;
            settings_defaults(&g_set);
            settings_save();
        }
        g_mb_addr = g_set.mb_addr;
        ir_seed_baseline_from_unit();
        return;
    }
    if (g_ee_op == EE_OP_SET_SAVE) {
        if (g_ee_job_ok == 0u) {
            return;
        }
        if (ee_verify_match(SETTINGS_BLOB_LEN) == 0u) {
            g_ee_err = EE_ERR_VERIFY;
        } else {
            g_set_dirty = 0u;
        }
        return;
    }
    if (g_ee_op == EE_OP_FAN_LOAD) {
        if (g_ee_job_ok != 0u) {
            (void)fan_tune_unpack(g_ee_buf);
        }
        return;
    }
    if (g_ee_op == EE_OP_FAN_SAVE) {
        if (g_ee_job_ok != 0u && ee_verify_match(FAN_TUNE_LEN) != 0u) {
            g_fan_tune_dirty = 0u;
        } else if (g_ee_job_ok != 0u) {
            g_ee_err = EE_ERR_VERIFY;
        }
        return;
    }
    if (g_ee_op == EE_OP_GAP_LOAD) {
        if (g_ee_job_ok != 0u
            && gap_blob_unpack(g_ee_buf, &open_tf, &close_tf) != 0u) {
            g_open_thresh_tf = open_tf;
            g_close_thresh_tf = close_tf;
        }
        return;
    }
    if (g_ee_op == EE_OP_GAP_SAVE) {
        if (g_ee_job_ok != 0u && ee_verify_match(GAP_LEN) != 0u) {
            g_gap_dirty = 0u;
        } else if (g_ee_job_ok != 0u) {
            g_ee_err = EE_ERR_VERIFY;
        }
        return;
    }
    if (g_ee_op == EE_OP_CLI_LOAD) {
        if (g_ee_job_ok != 0u && climate_blob_unpack(g_ee_buf, &saved) != 0u) {
            climate_to_ram(&saved);
        }
        return;
    }
    if (g_ee_op == EE_OP_CLI_SAVE) {
        if (g_ee_job_ok != 0u && ee_verify_match(CLIMATE_LEN) != 0u) {
            g_climate_dirty = 0u;
        } else if (g_ee_job_ok != 0u) {
            g_ee_err = EE_ERR_VERIFY;
        }
        return;
    }
    if (g_ee_op == EE_OP_WD_LOAD) {
        g_wd_restarts = 0u;
        if (g_ee_job_ok != 0u && g_ee_buf[0] == WD_EE_MAGIC) {
            sum = (unsigned int)g_ee_buf[0] + (unsigned int)g_ee_buf[1]
                + (unsigned int)g_ee_buf[2];
            if (g_ee_buf[3] == (unsigned char)(sum & 0xFFu)) {
                g_wd_restarts = (unsigned int)g_ee_buf[1]
                    | ((unsigned int)g_ee_buf[2] << 8);
            }
        }
        if ((g_reset_sr & RST_SR_IWDGF) != 0u && g_wd_restarts < 65535u) {
            g_wd_restarts++;
        }
        g_ee_buf[0] = WD_EE_MAGIC;
        g_ee_buf[1] = (unsigned char)(g_wd_restarts & 0xFFu);
        g_ee_buf[2] = (unsigned char)(g_wd_restarts >> 8);
        sum = (unsigned int)g_ee_buf[0] + (unsigned int)g_ee_buf[1]
            + (unsigned int)g_ee_buf[2];
        g_ee_buf[3] = (unsigned char)(sum & 0xFFu);
        if ((g_reset_sr & RST_SR_IWDGF) != 0u) {
            ee_start_save(EE_OP_WD_SAVE, WD_EE_ADDR, WD_EE_LEN);
        }
        return;
    }
    if (g_ee_op == EE_OP_WD_SAVE) {
        if (g_ee_job_ok != 0u && ee_verify_match(WD_EE_LEN) == 0u) {
            g_ee_err = EE_ERR_VERIFY;
        }
    }
}

/* Boot waits here, one EEPROM slice at a time, and refreshes the watchdog
   between slices. The main loop does not use this wait. */
static void ee_boot_wait(void)
{
    while (g_ee_job != EE_JOB_NONE) {
        refresh_display();
        ee_pump(EE_SLICE_MS);
        iwdg_refresh();
    }
}

/* One slice per main-loop pass. Start at most one pending save when idle. */
static void ee_service(void)
{
    if (g_ee_job != EE_JOB_NONE) {
        ee_pump(EE_SLICE_MS);
        return;
    }
    if (g_set_reload != 0u) {
        settings_load();
        return;
    }
    if (g_set_dirty != 0u && g_sp_show == 0u) {
        settings_save();
        return;
    }
    if (g_fan_tune_dirty != 0u) {
        fan_tune_save();
        return;
    }
    if (g_gap_dirty != 0u) {
        gap_save();
        return;
    }
    if (g_climate_dirty != 0u) {
        climate_save();
    }
}

static void climate_mark_dirty(void)
{
    g_climate_dirty = 1u;
}

static unsigned char menu_value_for_param(unsigned char p)
{
    switch (p) {
    case 1u: return g_set.sp_hi_f;
    case 2u: return g_set.sp_lo_f;
    case 3u: return g_set.cool_sp_f;
    case 4u: return g_set.heat_sp_f;
    case 7u: return g_set.comfort_floor;
    case 8u: return g_set.cool_stop;
    case 9u: return g_set.ultra_low;
    case 10u: return g_set.valve_fitted;
    case 12u: return g_set.units_f;
    case 14u: return g_set.mb_addr;
    case 15u: return g_set.ir_lockout; /* 0 remote OK, 1 remote locked */
    case 21u: return g_set.room_src;
    case 22u: return g_set.humid_tgt;
    default: return 0u;
    }
}

static void menu_apply_value(unsigned char p, unsigned char v)
{
    switch (p) {
    case 1u: g_set.sp_hi_f = v; break;
    case 2u: g_set.sp_lo_f = v; break;
    case 3u:
        if (v < g_set.sp_lo_f) {
            v = g_set.sp_lo_f;
        }
        if (v > g_set.sp_hi_f) {
            v = g_set.sp_hi_f;
        }
        g_set.cool_sp_f = v;
        break;
    case 4u:
        if (v < g_set.sp_lo_f) {
            v = g_set.sp_lo_f;
        }
        if (v > g_set.sp_hi_f) {
            v = g_set.sp_hi_f;
        }
        g_set.heat_sp_f = v;
        break;
    case 7u: g_set.comfort_floor = v; break;
    case 8u: g_set.cool_stop = (v != 0u) ? 1u : 0u; break;
    case 9u: g_set.ultra_low = (v != 0u) ? 1u : 0u; break;
    case 10u: g_set.valve_fitted = (v != 0u) ? 1u : 0u; break;
    case 12u: g_set.units_f = (v != 0u) ? 1u : 0u; break;
    case 14u:
        if (v >= 1u && v <= 99u) {
            g_set.mb_addr = v;
        }
        break;
    case 15u: g_set.ir_lockout = (v != 0u) ? 1u : 0u; break;
    case 21u: g_set.room_src = (v != 0u) ? 1u : 0u; break;
    case 22u:
        if (v > 99u) {
            v = 99u;
        }
        g_set.humid_tgt = v;
        break;
    default:
        break;
    }
}

/* ---- UART2 Modbus ---- */

static void uart2_init(void)
{
    BIT_SET(PD_DDR, 1u << 5);
    BIT_SET(PD_CR1, 1u << 5);
    BIT_CLR(PD_DDR, 1u << 6);
    BIT_SET(PD_CR1, 1u << 6);

    BIT_CLR(PD_ODR, 1u << 4);
    BIT_SET(PD_DDR, 1u << 4);
    BIT_SET(PD_CR1, 1u << 4);

    UART2_CR1 = 0x00;
    UART2_CR3 = 0x00;
    if (g_clk_hse != 0u) {
        UART2_BRR2 = 0x00;
        UART2_BRR1 = 0x48;
    } else {
        UART2_BRR2 = 0x03;
        UART2_BRR1 = 0x68;
    }
    UART2_CR2 = (unsigned char)(UART2_CR2_TEN | UART2_CR2_REN | UART2_CR2_RIEN);
}

void uart2_rx_isr(void) __interrupt(UART2_RX_IRQ)
{
    unsigned char sr;
    unsigned char b;

    sr = UART2_SR;
    b = UART2_DR;

    if (g_txing != 0u) {
        return;
    }
    if ((sr & UART2_SR_RXNE) == 0u && (sr & UART2_SR_OR) == 0u) {
        return;
    }
    if (g_rx_len < MB_RX_MAX) {
        g_rx[g_rx_len] = b;
        g_rx_len++;
    }
    g_gap_ms = 0u;
}

static void de_tx(void)
{
    BIT_SET(PD_ODR, 1u << 4);
}

static void de_rx(void)
{
    BIT_CLR(PD_ODR, 1u << 4);
}

static unsigned int mb_crc16(const unsigned char *buf, unsigned char len)
{
    unsigned int crc;
    unsigned char i;

    crc = 0xFFFFu;
    while (len != 0u) {
        crc = (unsigned int)(crc ^ (unsigned int)(*buf));
        for (i = 0u; i < 8u; i++) {
            if ((crc & 1u) != 0u) {
                crc = (unsigned int)((crc >> 1) ^ 0xA001u);
            } else {
                crc = (unsigned int)(crc >> 1);
            }
        }
        buf++;
        len--;
    }
    return crc;
}

/* During Modbus TX, keep digits alive — unless raw IR arm, where PE1 mux
   RMW can glitch PE0 and dump traffic otherwise drops the next press. */
static void mb_tx_idle_poll(void)
{
    unsigned char lvl;

    if (g_ir_raw_arm != 0u && g_ir_busy == 0u && g_ir_pass_done == 0u) {
        lvl = ir_pe0();
        if (g_ir_prev_pe0 != 0u && lvl == 0u) {
            ir_capture();
            return;
        }
        g_ir_prev_pe0 = lvl;
        return;
    }
    mux_poll();
}

static void mb_tx(const unsigned char *buf, unsigned char len)
{
    unsigned char i;
    unsigned int guard;

    /* TIM4 free-runs; mux_poll uses fast 1 ms slots while DE is high. */
    g_txing = 1u;
    g_busy_mux = 1u;
    de_tx();
    spin_n(20u);

    for (i = 0u; i < len; i++) {
        guard = 20000u;
        while ((UART2_SR & UART2_SR_TXE) == 0u) {
            mb_tx_idle_poll();
            if (guard == 0u) {
                break;
            }
            guard--;
        }
        UART2_DR = buf[i];
        mb_tx_idle_poll();
    }

    guard = 20000u;
    while ((UART2_SR & UART2_SR_TC) == 0u) {
        mb_tx_idle_poll();
        if (guard == 0u) {
            break;
        }
        guard--;
    }

    de_rx();
    if ((UART2_SR & UART2_SR_RXNE) != 0u) {
        (void)UART2_DR;
    }
    g_txing = 0u;
    g_busy_mux = 0u;
    /* Leave last mux_poll slot lit — trailing blank here was the same
       full-panel flicker FW 412 removed from refresh_display / EEPROM. */

    if (g_addr_pending != 0u) {
        g_mb_addr = g_pending_addr;
        g_set.mb_addr = g_pending_addr;
        g_addr_pending = 0u;
        settings_mark_dirty();
    }
}

static void mb_exception(unsigned char fc, unsigned char code)
{
    unsigned char tx[5];
    unsigned int crc;

    tx[0] = g_mb_addr;
    tx[1] = (unsigned char)(fc | 0x80u);
    tx[2] = code;
    crc = mb_crc16(tx, 3u);
    tx[3] = (unsigned char)(crc & 0xFFu);
    tx[4] = (unsigned char)(crc >> 8);
    mb_tx(tx, 5u);
}

/* Never return 0xFFFF from a mapped reg — mb_reply treats that as illegal. */
static unsigned int reg_u16(unsigned int v)
{
    return (v == 0xFFFFu) ? 0xFFFEu : v;
}

/* Modbus wire units: internal always tenths/whole °F; 28420=0 → °C on wire. */
static int tf_to_tc_tenths(int tf)
{
    long n;

    n = ((long)tf - 320L) * 5L;
    if (n >= 0L) {
        return (int)(n / 9L);
    }
    return (int)(-((-n) / 9L));
}

static int tc_to_tf_tenths(int tc)
{
    return (int)(((long)tc * 9L) / 5L + 320L);
}

static unsigned char f_to_c_whole(unsigned char f)
{
    if (f < 32u) {
        return 0u;
    }
    /* round((f-32)*5/9) */
    return (unsigned char)(((unsigned int)(f - 32u) * 5u + 4u) / 9u);
}

static unsigned char c_to_f_whole(unsigned char c)
{
    return (unsigned char)(((unsigned int)c * 9u + 2u) / 5u + 32u);
}

static unsigned int mb_temp_from_tf(int tf)
{
    if (g_set.mb_temp_f != 0u) {
        return reg_u16((unsigned int)tf);
    }
    return reg_u16((unsigned int)tf_to_tc_tenths(tf));
}

static unsigned int mb_sp_tenths_from_f(unsigned char f)
{
    if (g_set.mb_temp_f != 0u) {
        return (unsigned int)f * 10u;
    }
    return (unsigned int)tf_to_tc_tenths((int)f * 10);
}

static unsigned int mb_limit_from_f(unsigned char f)
{
    if (g_set.mb_temp_f != 0u) {
        return (unsigned int)f;
    }
    return (unsigned int)f_to_c_whole(f);
}

static unsigned int input_get(unsigned int addr); /* defined below */

static unsigned int holding_get(unsigned int addr)
{
    switch (addr) {
    case 28301u:
        /* Only 0/1 — never leak an IR NEC cmd (e.g. Power=188) via Modbus. */
        return (g_set.on_off != 0u) ? 1u : 0u;
    case 28302u: return (unsigned int)g_set.mode;
    case 28303u: return (unsigned int)g_set.fan;
    case 28306u:
    case 28307u: return 0u;
    case 28308u: return mb_limit_from_f(g_set.sp_hi_f);
    case 28309u: return mb_limit_from_f(g_set.sp_lo_f);
    case 28310u: return mb_sp_tenths_from_f(g_set.cool_sp_f);
    case 28311u: return mb_sp_tenths_from_f(g_set.heat_sp_f);
    case 28312u: return mb_sp_tenths_from_f(g_set.cool_sp_f);
    case 28313u: return mb_sp_tenths_from_f(g_set.heat_sp_f);
    case 28314u: return mb_limit_from_f(g_set.comfort_floor);
    case 28315u: return (unsigned int)g_set.cool_stop;
    case 28316u: return (unsigned int)g_set.ultra_low;
    case 28317u: return (unsigned int)g_set.valve_fitted;
    case 28318u: return 0u;
    case 28319u: return (unsigned int)g_set.units_f;
    case 28320u: return 1u;
    case 28321u: return (unsigned int)g_set.mb_addr;
    case 28322u: return (unsigned int)g_set.ir_lockout; /* param 15 */
    case 28323u: return (unsigned int)g_set.ir_remote_f; /* inferred remote °F */
    case 28328u: return (unsigned int)g_set.room_src;
    case 28329u: return (unsigned int)g_set.humid_tgt;
    case 28401u: return g_kp_x100;
    case 28402u: return g_ti_s;
    case 28403u: return g_td_s;
    case 28404u: return g_pid_interval_s;
    case 28405u: return g_set.fan_min_rpm;
    case 28406u: return g_set.fan_max_rpm;
    case 28407u: return g_set.custom_rpm;
    case 28408u: return g_open_thresh_tf;
    case 28409u: return g_close_thresh_tf;
    case 28410u: return g_close_delay_s;
    case 28411u: return g_valve_min_on_s;
    case 28412u: return g_valve_min_off_s;
    case 28413u: return (unsigned int)g_humid_band;
    case 28414u: return (unsigned int)g_dehum_floor_f;
    case 28415u: return (unsigned int)g_gain_ref_f;
    case 28416u: return (unsigned int)g_coil_on_f;
    case 28417u: return (unsigned int)g_coil_off_f;
    case 28418u: return g_dew_margin_tf;
    case 28419u: return g_fan_min_run_s;
    case 28420u: return (unsigned int)g_set.mb_temp_f;
    case 28421u: return g_fan_kp_x100;
    case 28422u: return g_fan_ki_div;
    case 28423u: return g_fan_err_dead;
    case 28424u: return g_fan_loop_ms;
    case 28425u: return g_fan_duty_min;
    case 28426u: return (unsigned int)g_fan_tach_avg_n;
    case 28427u: return g_fan_slew_t;
    case 28428u: return 0u; /* write 1 to restore inner-fan defaults */
    case 28429u: return g_fan_seed_ultra;
    case 28430u: return g_fan_seed_low;
    case 28431u: return g_fan_seed_med;
    case 28432u: return g_fan_seed_high;
    case 28501u: return (unsigned int)g_ovrd_en;
    case 28502u: return (unsigned int)g_ovrd_valve;
    case 28503u: return reg_u16(g_ovrd_fan_rpm);
    case 28504u: return (unsigned int)g_verbosity;
    case 28505u: return (unsigned int)g_ir_learn; /* 0 off; 1..5 learn slot */
    case 28506u: return (unsigned int)g_ir_dump_base; /* pulse dump start idx */
    case 28507u: return (unsigned int)g_ir_raw_arm;   /* 1 = raw tick dump */
    case 28508u: return (unsigned int)g_dht_pin;      /* 0=CN6/PB0, 1=SWIM/PD1 */
    case 28510u: return (unsigned int)g_set.ir_power;
    case 28511u: return (unsigned int)g_set.ir_mode;
    case 28512u: return (unsigned int)g_set.ir_fan;
    case 28513u: return (unsigned int)g_set.ir_up;
    case 28514u: return (unsigned int)g_set.ir_down;
    default:
        /* Debug/status 468xx–469xx also via FC03 — tools often use holdings. */
        if (addr >= 46801u && addr <= 46986u) {
            return input_get(addr);
        }
        if (addr >= 28301u && addr <= 28514u) {
            return 0u;
        }
        return 0xFFFFu;
    }
}

/* Returns 0 ok, 2 illegal addr, 3 illegal value. Saves EEPROM if changed. */
static unsigned char holding_set(unsigned int addr, unsigned int val)
{
    unsigned char changed;
    unsigned char whole;

    changed = 0u;

    switch (addr) {
    case 28301u:
        if (val > 1u) {
            return 3u;
        }
        if (g_set.on_off != (unsigned char)val) {
            g_set.on_off = (unsigned char)val;
            changed = 1u;
            fan_apply_mode();
            refresh_patterns(); /* blank or restore panel immediately */
        }
        break;
    case 28302u:
        if (val > 4u) {
            return 3u;
        }
        /* Dehumidify only while DHT22 is healthy — else exception 03. */
        if (val == (unsigned int)CTRL_MODE_DEHUM && dht_ok_for_dehum() == 0u) {
            return 3u;
        }
        if (g_set.mode != (unsigned char)val) {
            g_set.mode = (unsigned char)val;
            changed = 1u;
        }
        break;
    case 28303u:
        if (!(val == 1u || val == 2u || val == 3u || val == 4u
              || val == 6u || val == 7u)) {
            return 3u;
        }
        if (g_set.fan != (unsigned char)val) {
            g_set.fan = (unsigned char)val;
            changed = 1u;
            fan_apply_mode();
        }
        break;
    case 28306u:
    case 28307u:
    case 28312u:
    case 28313u:
    case 28318u:
    case 28320u:
        /* Accepted and ignored. */
        break;
    case 28308u:
        if (val > 99u) {
            return 3u;
        }
        whole = (g_set.mb_temp_f != 0u)
            ? (unsigned char)val
            : c_to_f_whole((unsigned char)val);
        if (g_set.sp_hi_f != whole) {
            g_set.sp_hi_f = whole;
            changed = 1u;
        }
        break;
    case 28309u:
        if (val > 99u) {
            return 3u;
        }
        whole = (g_set.mb_temp_f != 0u)
            ? (unsigned char)val
            : c_to_f_whole((unsigned char)val);
        if (g_set.sp_lo_f != whole) {
            g_set.sp_lo_f = whole;
            changed = 1u;
        }
        break;
    case 28310u:
        if (g_set.mb_temp_f != 0u) {
            whole = (unsigned char)((val + 5u) / 10u);
        } else {
            whole = (unsigned char)((tc_to_tf_tenths((int)val) + 5) / 10);
        }
        if (whole < g_set.sp_lo_f || whole > g_set.sp_hi_f) {
            return 3u;
        }
        if (g_set.cool_sp_f != whole) {
            g_set.cool_sp_f = whole;
            changed = 1u;
        }
        break;
    case 28311u:
        if (g_set.mb_temp_f != 0u) {
            whole = (unsigned char)((val + 5u) / 10u);
        } else {
            whole = (unsigned char)((tc_to_tf_tenths((int)val) + 5) / 10);
        }
        if (whole < g_set.sp_lo_f || whole > g_set.sp_hi_f) {
            return 3u;
        }
        if (g_set.heat_sp_f != whole) {
            g_set.heat_sp_f = whole;
            changed = 1u;
        }
        break;
    case 28314u:
        if (val > 99u) {
            return 3u;
        }
        whole = (g_set.mb_temp_f != 0u)
            ? (unsigned char)val
            : c_to_f_whole((unsigned char)val);
        if (g_set.comfort_floor != whole) {
            g_set.comfort_floor = whole;
            changed = 1u;
        }
        break;
    case 28315u:
    case 28316u:
    case 28317u:
    case 28319u:
    case 28328u:
        if (val > 1u) {
            return 3u;
        }
        {
            unsigned char *p;
            if (addr == 28315u) {
                p = &g_set.cool_stop;
            } else if (addr == 28316u) {
                p = &g_set.ultra_low;
            } else if (addr == 28317u) {
                p = &g_set.valve_fitted;
            } else if (addr == 28319u) {
                p = &g_set.units_f;
            } else {
                p = &g_set.room_src;
            }
            if (*p != (unsigned char)val) {
                *p = (unsigned char)val;
                changed = 1u;
            }
        }
        break;
    case 28321u:
        if (val < 1u || val > 99u) {
            return 3u;
        }
        /* Apply after the reply has been sent. */
        g_pending_addr = (unsigned char)val;
        g_addr_pending = 1u;
        break;
    case 28322u:
        /* Param 15: IR remote lockout (0=apply OK, 1=ignore IR). Panel OK. */
        if (val > 1u) {
            return 3u;
        }
        if (g_set.ir_lockout != (unsigned char)val) {
            g_set.ir_lockout = (unsigned char)val;
            changed = 1u;
        }
        break;
    case 28323u:
        /* Seed inferred remote UI °F; 0 = unknown. Reseed IR baseline. */
        if (val != 0u
            && (val < (unsigned int)g_set.sp_lo_f
                || val > (unsigned int)g_set.sp_hi_f)) {
            return 3u;
        }
        if (g_set.ir_remote_f != (unsigned char)val) {
            g_set.ir_remote_f = (unsigned char)val;
            changed = 1u;
        }
        ir_seed_baseline_from_unit();
        g_ir_last_temp_ms = 0u;
        break;
    case 28329u:
        if (val > 99u) {
            return 3u;
        }
        if (g_set.humid_tgt != (unsigned char)val) {
            g_set.humid_tgt = (unsigned char)val;
            changed = 1u;
        }
        break;
    case 28401u:
        if (g_kp_x100 != val) {
            g_kp_x100 = val;
            climate_mark_dirty();
        }
        break;
    case 28402u:
        if (g_ti_s != val) {
            g_ti_s = val;
            climate_mark_dirty();
        }
        break;
    case 28403u:
        if (g_td_s != val) {
            g_td_s = val;
            climate_mark_dirty();
        }
        break;
    case 28404u:
        if (val == 0u) {
            return 3u;
        }
        if (g_pid_interval_s != val) {
            g_pid_interval_s = val;
            climate_mark_dirty();
        }
        break;
    case 28405u:
        if (g_set.fan_min_rpm != val) {
            g_set.fan_min_rpm = val;
            changed = 1u;
            fan_apply_mode();
        }
        break;
    case 28406u:
        if (g_set.fan_max_rpm != val) {
            g_set.fan_max_rpm = val;
            changed = 1u;
            fan_apply_mode();
        }
        break;
    case 28407u:
        if (g_set.custom_rpm != val) {
            g_set.custom_rpm = val;
            changed = 1u;
            fan_apply_mode();
        }
        break;
    case 28408u:
        if (g_open_thresh_tf != val) {
            g_open_thresh_tf = val;
            gap_mark_dirty();
        }
        break;
    case 28409u:
        if (g_close_thresh_tf != val) {
            g_close_thresh_tf = val;
            gap_mark_dirty();
        }
        break;
    case 28410u:
        if (g_close_delay_s != val) {
            g_close_delay_s = val;
            climate_mark_dirty();
        }
        break;
    case 28411u:
        if (g_valve_min_on_s != val) {
            g_valve_min_on_s = val;
            climate_mark_dirty();
        }
        break;
    case 28412u:
        if (g_valve_min_off_s != val) {
            g_valve_min_off_s = val;
            climate_mark_dirty();
        }
        break;
    case 28413u:
        if (val > 20u) {
            return 3u;
        }
        if (g_humid_band != (unsigned char)val) {
            g_humid_band = (unsigned char)val;
            climate_mark_dirty();
        }
        break;
    case 28414u:
        if (val > 99u) {
            return 3u;
        }
        if (g_dehum_floor_f != (unsigned char)val) {
            g_dehum_floor_f = (unsigned char)val;
            climate_mark_dirty();
        }
        break;
    case 28415u:
        /* Gain scheduling reference ΔT °F; 0 = off. */
        if (val > 99u) {
            return 3u;
        }
        if (g_gain_ref_f != (unsigned char)val) {
            g_gain_ref_f = (unsigned char)val;
            climate_mark_dirty();
        }
        break;
    case 28416u:
        if (val > 99u) {
            return 3u;
        }
        if (g_coil_on_f != (unsigned char)val) {
            g_coil_on_f = (unsigned char)val;
            climate_mark_dirty();
        }
        break;
    case 28417u:
        if (val > 99u) {
            return 3u;
        }
        if (g_coil_off_f != (unsigned char)val) {
            g_coil_off_f = (unsigned char)val;
            climate_mark_dirty();
        }
        break;
    case 28418u:
        if (val > 100u) {
            return 3u;
        }
        if (g_dew_margin_tf != val) {
            g_dew_margin_tf = val;
            climate_mark_dirty();
        }
        break;
    case 28419u:
        if (g_fan_min_run_s != val) {
            g_fan_min_run_s = val;
            climate_mark_dirty();
        }
        break;
    case 28420u:
        if (val > 1u) {
            return 3u;
        }
        if (g_set.mb_temp_f != (unsigned char)val) {
            g_set.mb_temp_f = (unsigned char)val;
            changed = 1u;
        }
        break;
    /* Inner fan PI. Apply now; EEPROM save after the Modbus reply. */
    case 28421u:
        if (val > 2000u) {
            return 3u;
        }
        if (g_fan_kp_x100 != val) {
            g_fan_kp_x100 = val;
            fan_tune_mark_dirty();
        }
        break;
    case 28422u:
        if (val > 4096u) {
            return 3u;
        }
        if (g_fan_ki_div != val) {
            g_fan_ki_div = val;
            fan_tune_mark_dirty();
        }
        break;
    case 28423u:
        if (val > 500u) {
            return 3u;
        }
        if (g_fan_err_dead != val) {
            g_fan_err_dead = val;
            fan_tune_mark_dirty();
        }
        break;
    case 28424u:
        if (val < 20u || val > 2000u) {
            return 3u;
        }
        if (g_fan_loop_ms != val) {
            g_fan_loop_ms = val;
            fan_tune_mark_dirty();
        }
        break;
    case 28425u:
        if (val > 500u) {
            return 3u;
        }
        if (g_fan_duty_min != val) {
            g_fan_duty_min = val;
            fan_tune_mark_dirty();
        }
        break;
    case 28426u:
        if (val < 1u || val > 16u) {
            return 3u;
        }
        if (g_fan_tach_avg_n != (unsigned char)val) {
            g_fan_tach_avg_n = (unsigned char)val;
            fan_tune_mark_dirty();
        }
        break;
    case 28427u:
        if (val > 500u) {
            return 3u;
        }
        if (g_fan_slew_t != val) {
            g_fan_slew_t = val;
            fan_tune_mark_dirty();
        }
        break;
    case 28428u:
        if (val > 1u) {
            return 3u;
        }
        if (val == 1u) {
            fan_tune_defaults();
            fan_tune_mark_dirty();
        }
        break;
    case 28429u:
        if (val > 1000u) {
            return 3u;
        }
        if (g_fan_seed_ultra != val) {
            g_fan_seed_ultra = val;
            fan_tune_mark_dirty();
        }
        break;
    case 28430u:
        if (val > 1000u) {
            return 3u;
        }
        if (g_fan_seed_low != val) {
            g_fan_seed_low = val;
            fan_tune_mark_dirty();
        }
        break;
    case 28431u:
        if (val > 1000u) {
            return 3u;
        }
        if (g_fan_seed_med != val) {
            g_fan_seed_med = val;
            fan_tune_mark_dirty();
        }
        break;
    case 28432u:
        if (val > 1000u) {
            return 3u;
        }
        if (g_fan_seed_high != val) {
            g_fan_seed_high = val;
            fan_tune_mark_dirty();
        }
        break;
    case 28501u:
        if (val > 1u) {
            return 3u;
        }
        if (val != 0u) {
            g_ovrd_en = 1u;
            g_ctrl.ovrd_remain_s = 0u; /* control_tick re-arms 30 min */
        } else {
            g_ovrd_en = 0u;
            g_ctrl.ovrd_remain_s = 0u;
            g_ctrl.valve_lock_s = 0u;
            g_ctrl.valve_want = 0u;
            valve_drive(0u);
            g_ctrl.valve_on = 0u;
        }
        break;
    case 28502u:
        if (val > 1u) {
            return 3u;
        }
        g_ovrd_valve = (unsigned char)val;
        break;
    case 28503u:
        /* Forced fan rpm while 28501 override is on. 0 = force fan off. */
        g_ovrd_fan_rpm = val;
        break;
    case 28504u:
        /* 0=compact, 1=extra 46924–46929, 2=also PB7 / pin 14 soft-UART. */
        if (val > 2u) {
            return 3u;
        }
        g_verbosity = (unsigned char)val;
        if (g_verbosity >= DBG_UART_VERB) {
            dbg_uart_idle_high();
        }
        break;
    case 28505u:
        /* Arm IR learn: next valid NEC command becomes that key.
           0=cancel, 1=Power, 2=Mode, 3=Fan, 4=Up, 5=Down. */
        if (val > 5u) {
            return 3u;
        }
        g_ir_learn = (unsigned char)val;
        g_ir_status = (g_ir_learn != 0u) ? IR_STS_LEARN : IR_STS_IDLE;
        /* Forget prior key so the next press is not a NEC repeat of Power. */
        if (g_ir_learn != 0u) {
            g_ir_have_last = 0u;
            g_ir_frames = 0u;
        }
        break;
    case 28506u:
        /* Pulse dump window start (0..IR_PULSE_MAX-1); 46949–46972. */
        if (val >= IR_PULSE_MAX) {
            return 3u;
        }
        g_ir_dump_base = (unsigned char)val;
        break;
    case 28507u:
        /* Raw IR dump arm: tick dump, no keep-tail, IRQ-quiet capture. */
        g_ir_raw_arm = (val != 0u) ? 1u : 0u;
        if (g_ir_raw_arm != 0u) {
            g_ir_dump_base = 0u;
        }
        break;
    case 28508u:
        /* DHT data pin: 0 = CN6/PB0, 1 = PROG1 SWIM/PD1. Saved to EEPROM. */
        if (val > 1u) {
            return 3u;
        }
        if ((unsigned char)val != g_dht_pin) {
            BIT_CLR(PB_CR2, 1u << 0);
            BIT_CLR(PD_CR2, 1u << 1);
            g_dht_pin = (unsigned char)val;
            climate_mark_dirty();
            if (g_dht_pin == DHT_PIN_PD1
                && g_swd_done == 0u
                && g_swd_skip == 0u
                && g_ms >= DHT_SWD_DELAY_MS) {
                dht_apply_swd();
            } else {
                dht_line_release();
                g_dht_last_ms = g_ms;
            }
        }
        break;
    case 28510u:
    case 28511u:
    case 28512u:
    case 28513u:
    case 28514u:
        if (val > 255u) {
            return 3u;
        }
        if (addr == 28510u) {
            g_set.ir_power = (unsigned char)val;
        } else if (addr == 28511u) {
            g_set.ir_mode = (unsigned char)val;
        } else if (addr == 28512u) {
            g_set.ir_fan = (unsigned char)val;
        } else if (addr == 28513u) {
            g_set.ir_up = (unsigned char)val;
        } else {
            g_set.ir_down = (unsigned char)val;
        }
        g_set.ir_map_ok = 1u;
        changed = 1u;
        break;
    default:
        if (addr >= 28301u && addr <= 28514u) {
            return 0u; /* ignore unknown in range */
        }
        return 2u;
    }

    if (changed != 0u) {
        /* Defer EEPROM until after Modbus TX so DE/reply isn't starved. */
        settings_mark_dirty();
    }
    return 0u;
}

static unsigned int input_get(unsigned int addr)
{
    switch (addr) {
    case 46801u:
        return g_fault_room ? 32767u : mb_temp_from_tf(g_room_tf);
    case 46802u:
        return g_fault_coil ? 32767u : mb_temp_from_tf(g_coil_tf);
    case 46803u:
        return (g_set.on_off != 0u) ? (unsigned int)g_set.fan : 0u;
    case 46804u: return reg_u16(g_fan_meas_rpm);
    case 46805u: return g_ctrl.valve_on ? 1u : 0u; /* PB4 / pin 17 → RLY1 */
    case 46806u: return 0u;           /* CN5 stub */
    case 46807u: return 0u;           /* CN3 stub */
    case 46808u: return g_fan_e0 ? 1u : 0u;
    case 46809u: return g_fault_room ? 1u : 0u;
    case 46810u: return g_fault_coil ? 1u : 0u;
    case 46811u:
        return g_dht_valid ? reg_u16(g_dht_humid_x10) : 0u;
    case 46812u:
        return g_dht_valid ? mb_temp_from_tf(g_dht_temp_tf) : 32767u;
    case 46813u: return g_dht_fault ? 1u : 0u;
    case 46814u: return reg_u16(g_ctrl.pid_out_pct);
    case 46815u: return reg_u16(g_fan_target_rpm);
    case 46816u:
        return g_dht_valid ? mb_temp_from_tf(g_dht_dew_tf) : 32767u;
    case 46901u: return (unsigned int)FW_VERSION;
    case 46902u: return reg_u16(g_minutes);
    case 46903u: return (unsigned int)g_clk_hse; /* 1 = HSE (spare uses as clock flag) */
    case 46904u: return (unsigned int)g_pe2_live_shadow; /* PE2 / pin 34 (moved from 46911) */
    case 46905u: return reg_u16(g_room_adc);
    case 46906u: return reg_u16(g_coil_adc);
    case 46907u: return reg_u16((unsigned int)g_ctrl.pid_err_tf);
    case 46908u: return reg_u16((unsigned int)g_ctrl.pid_p_tenth);
    case 46909u: return reg_u16((unsigned int)g_ctrl.pid_i_tenth);
    case 46910u:
        /* Prefer min on/off lock; else override seconds remaining. */
        if (g_ctrl.valve_lock_s != 0u) {
            return reg_u16(g_ctrl.valve_lock_s);
        }
        return reg_u16(g_ctrl.ovrd_remain_s);
    case 46911u: return (unsigned int)g_ctrl.blocked; /* fan-blocked flags */
    case 46912u: return reg_u16(g_fan_duty_t);
    case 46913u: return reg_u16(g_tach_hz_x10);
    case 46914u: return reg_u16(g_dht_fail_count); /* DHT22 failed readings */
    case 46978u: return reg_u16(g_dht_ok_count);     /* good DHT reads */
    case 46979u: return reg_u16(g_dht_fail_noresp);  /* no presence / no response */
    case 46980u: return reg_u16(g_dht_fail_csum);    /* bad checksum / range */
    case 46981u: return reg_u16(g_dht_fail_bits);    /* incomplete bit frame */
    case 46982u: return reg_u16(g_dht_exti_edges);   /* EXTI edge count (debug) */
    case 46983u: return (unsigned int)g_dht_pin;     /* mirror of 28508 */
    case 46984u:
        /* SWIM/SWD state: bit0=SWD applied, bit1=Power-hold skip. */
        return (unsigned int)((g_swd_done != 0u) ? 1u : 0u)
             | (unsigned int)((g_swd_skip != 0u) ? 2u : 0u);
    case 46985u: return (unsigned int)g_reset_sr; /* RST_SR at this boot */
    case 46986u: return reg_u16(g_wd_restarts);   /* watchdog restart count */
    case 46915u: return reg_u16(g_mb_ok);
    case 46916u: return reg_u16(g_mb_crc_err);
    case 46917u: return reg_u16(g_ee_writes);
    case 46918u: return (unsigned int)g_ee_err;
    case 46919u:
        /* Lo = EEPROM load flag; hi = DHT bits captured on last attempt.
           After FW 405: hi byte > 0 means the DHT ISR saw edges (driver alive). */
        return (unsigned int)g_ee_load
             | ((unsigned int)g_dht_last_bits << 8);
    /* Control why-codes (always available; labels in README). */
    case 46920u: return (unsigned int)g_ctrl.valve_why;
    case 46921u: {
        unsigned char fw;
        fw = g_ctrl.fan_why;
        if (g_fan_e0 != 0u) {
            fw = CTRL_FW_OFF_E0;
        }
        return (unsigned int)fw;
    }
    case 46922u: return (unsigned int)g_ctrl.status_bits;
    case 46923u: return (unsigned int)g_ctrl.eff_mode;
    /* High verbosity extras (28504=1); else 0 to keep low-noise polls. */
    case 46924u:
        if (g_verbosity == 0u) {
            return 0u;
        }
        return reg_u16((unsigned int)g_ctrl.demand_tf);
    case 46925u:
        if (g_verbosity == 0u) {
            return 0u;
        }
        return (unsigned int)g_ctrl.climate_want;
    case 46926u:
        if (g_verbosity == 0u) {
            return 0u;
        }
        return (unsigned int)g_ctrl.valve_want;
    case 46927u:
        if (g_verbosity == 0u) {
            return 0u;
        }
        return reg_u16(g_ctrl.at_min_s);
    case 46928u:
        if (g_verbosity == 0u) {
            return 0u;
        }
        return reg_u16(g_ctrl.fan_run_s);
    case 46929u:
        if (g_verbosity == 0u) {
            return 0u;
        }
        return reg_u16(g_ctrl.pid_age_s);
    /* Why-event ring (always filled; no verbosity gate). */
    case 46930u: return reg_u16(g_dbg_seq);           /* push count */
    case 46931u: return (unsigned int)g_dbg_ring_i;   /* next write index */
    case 46932u: return g_dbg_ring[0];
    case 46933u: return g_dbg_ring[1];
    case 46934u: return g_dbg_ring[2];
    case 46935u: return g_dbg_ring[3];
    case 46936u: return g_dbg_ring[4];
    case 46937u: return g_dbg_ring[5];
    case 46938u: return g_dbg_ring[6];
    case 46939u: return g_dbg_ring[7];
    /* IR remote diagnostics (PE0 / pin 36). */
    case 46940u: return reg_u16(g_ir_last_addr);
    case 46941u:
        return (unsigned int)g_ir_last_cmd
             | ((unsigned int)g_ir_status << 8);
    case 46942u: return reg_u16(g_ir_frames);
    case 46943u: return (unsigned int)ir_pe0(); /* live PE0 level */
    case 46944u:
        return (unsigned int)g_set.ir_map_ok
             | ((unsigned int)g_ir_learn << 8);
    case 46945u:
        return (unsigned int)g_ir_last_key; /* IR_MAP_* or 0xFF */
    case 46946u:
        /* Lo = published pulse count; hi = last fail reason (IR_FAIL_*). */
        return (unsigned int)g_ir_npulses_pub
             | ((unsigned int)g_ir_fail << 8);
    case 46947u:
        return reg_u16(g_ir_dbg_a); /* leader-low ticks */
    case 46948u:
        return reg_u16(g_ir_dbg_b); /* leader-high ticks */
    case 46973u:
        /* lo = best bit count; hi = max half-period in ~100 µs (gap prove). */
        return (unsigned int)g_ir_bits_got
             | ((unsigned int)g_ir_max_space_u100 << 8);
    case 46974u:
        return (unsigned int)g_ir_gree_pub[0]
             | ((unsigned int)g_ir_gree_pub[1] << 8);
    case 46975u:
        return (unsigned int)g_ir_gree_pub[2]
             | ((unsigned int)g_ir_gree_pub[3] << 8);
    case 46976u:
        return (unsigned int)g_ir_gree_pub[4]
             | ((unsigned int)g_ir_gree_pub[5] << 8);
    case 46977u:
        return (unsigned int)g_ir_gree_pub[6]
             | ((unsigned int)g_ir_gree_pub[7] << 8);
    case 46949u:
    case 46950u:
    case 46951u:
    case 46952u:
    case 46953u:
    case 46954u:
    case 46955u:
    case 46956u:
    case 46957u:
    case 46958u:
    case 46959u:
    case 46960u:
    case 46961u:
    case 46962u:
    case 46963u:
    case 46964u:
    case 46965u:
    case 46966u:
    case 46967u:
    case 46968u:
    case 46969u:
    case 46970u:
    case 46971u:
    case 46972u: {
        unsigned char base;

        if (g_ir_raw_arm != 0u) {
            /* One TIM2 tick count per reg from published (frozen) buffer. */
            base = (unsigned char)(g_ir_dump_base
                 + (unsigned char)(addr - 46949u));
            if (base < g_ir_npulses_pub) {
                return reg_u16(g_ir_pulses_pub[base]);
            }
            return 0u;
        }
        /* Packed ~100 µs dump: 48 half-periods from g_ir_dump_base. */
        {
            unsigned char p0;
            unsigned char p1;

            base = (unsigned char)(g_ir_dump_base
                 + (unsigned char)((addr - 46949u) * 2u));
            p0 = (base < g_ir_npulses_pub)
               ? ir_pulse_u100(g_ir_pulses_pub[base]) : 0u;
            p1 = ((unsigned char)(base + 1u) < g_ir_npulses_pub)
               ? ir_pulse_u100(g_ir_pulses_pub[base + 1u]) : 0u;
            return (unsigned int)p0 | ((unsigned int)p1 << 8);
        }
    }
    default:
        /* Contiguous poll window: holes in 46801–46985 are 0 stubs so a
           mid-block FC04/FC03 read never gets exception 2. */
        if (addr >= 46801u && addr <= 46986u) {
            return 0u;
        }
        return 0xFFFFu;
    }
}

static void mb_reply_regs(unsigned char fc, unsigned int start, unsigned int qty)
{
    unsigned char tx[MB_TX_MAX];
    unsigned char i;
    unsigned int v;
    unsigned int crc;
    unsigned char n;

    if (qty == 0u || qty > MB_MAX_REGS) {
        mb_exception(fc, 3u);
        return;
    }
    n = (unsigned char)(qty * 2u);
    if ((unsigned int)n + 5u > MB_TX_MAX) {
        mb_exception(fc, 3u);
        return;
    }

    tx[0] = g_mb_addr;
    tx[1] = fc;
    tx[2] = n;
    for (i = 0u; i < qty; i++) {
        if (fc == 3u) {
            v = holding_get((unsigned int)(start + i));
        } else {
            v = input_get((unsigned int)(start + i));
        }
        if (v == 0xFFFFu) {
            mb_exception(fc, 2u);
            return;
        }
        tx[(unsigned char)(3u + i * 2u)] = (unsigned char)(v >> 8);
        tx[(unsigned char)(4u + i * 2u)] = (unsigned char)(v & 0xFFu);
    }
    crc = mb_crc16(tx, (unsigned char)(3u + n));
    tx[(unsigned char)(3u + n)] = (unsigned char)(crc & 0xFFu);
    tx[(unsigned char)(4u + n)] = (unsigned char)(crc >> 8);
    mb_tx(tx, (unsigned char)(5u + n));
    g_mb_ok++;
}

static void mb_write_single(unsigned int addr, unsigned int val)
{
    unsigned char rc;
    unsigned char tx[8];
    unsigned int crc;

    rc = holding_set(addr, val);
    if (rc == 2u) {
        mb_exception(6u, 2u);
        return;
    }
    if (rc == 3u) {
        mb_exception(6u, 3u);
        return;
    }
    tx[0] = g_mb_addr;
    tx[1] = 6u;
    tx[2] = (unsigned char)(addr >> 8);
    tx[3] = (unsigned char)(addr & 0xFFu);
    tx[4] = (unsigned char)(val >> 8);
    tx[5] = (unsigned char)(val & 0xFFu);
    crc = mb_crc16(tx, 6u);
    tx[6] = (unsigned char)(crc & 0xFFu);
    tx[7] = (unsigned char)(crc >> 8);
    mb_tx(tx, 8u);
    g_mb_ok++;
}

static void mb_write_multi(unsigned int start, unsigned int qty,
                           const unsigned char *data, unsigned char byte_count)
{
    unsigned char i;
    unsigned char rc;
    unsigned char tx[8];
    unsigned int crc;
    unsigned int val;

    if (qty == 0u || qty > MB_MAX_REGS || byte_count != (unsigned char)(qty * 2u)) {
        mb_exception(16u, 3u);
        return;
    }
    for (i = 0u; i < qty; i++) {
        val = ((unsigned int)data[i * 2u] << 8) | (unsigned int)data[i * 2u + 1u];
        rc = holding_set((unsigned int)(start + i), val);
        if (rc == 2u) {
            mb_exception(16u, 2u);
            return;
        }
        if (rc == 3u) {
            mb_exception(16u, 3u);
            return;
        }
    }
    tx[0] = g_mb_addr;
    tx[1] = 16u;
    tx[2] = (unsigned char)(start >> 8);
    tx[3] = (unsigned char)(start & 0xFFu);
    tx[4] = (unsigned char)(qty >> 8);
    tx[5] = (unsigned char)(qty & 0xFFu);
    crc = mb_crc16(tx, 6u);
    tx[6] = (unsigned char)(crc & 0xFFu);
    tx[7] = (unsigned char)(crc >> 8);
    mb_tx(tx, 8u);
    g_mb_ok++;
}

static void mb_handle_frame(const unsigned char *frame, unsigned char len)
{
    unsigned int crc_rx;
    unsigned int crc_calc;
    unsigned char fc;
    unsigned int start;
    unsigned int qty;
    unsigned int val;

    if (len < 4u) {
        return;
    }
    if (frame[0] != g_mb_addr) {
        return;
    }

    crc_rx = (unsigned int)frame[len - 2u]
           | ((unsigned int)frame[len - 1u] << 8);
    crc_calc = mb_crc16(frame, (unsigned char)(len - 2u));
    if (crc_rx != crc_calc) {
        g_mb_crc_err++;
        return;
    }

    fc = frame[1];
    if (fc == 3u || fc == 4u) {
        if (len != 8u) {
            mb_exception(fc, 3u);
            return;
        }
        start = ((unsigned int)frame[2] << 8) | (unsigned int)frame[3];
        qty = ((unsigned int)frame[4] << 8) | (unsigned int)frame[5];
        mb_reply_regs(fc, start, qty);
        return;
    }
    if (fc == 6u) {
        if (len != 8u) {
            mb_exception(fc, 3u);
            return;
        }
        start = ((unsigned int)frame[2] << 8) | (unsigned int)frame[3];
        val = ((unsigned int)frame[4] << 8) | (unsigned int)frame[5];
        mb_write_single(start, val);
        return;
    }
    if (fc == 16u) {
        if (len < 9u) {
            mb_exception(fc, 3u);
            return;
        }
        start = ((unsigned int)frame[2] << 8) | (unsigned int)frame[3];
        qty = ((unsigned int)frame[4] << 8) | (unsigned int)frame[5];
        if (len != (unsigned char)(9u + frame[6])) {
            mb_exception(fc, 3u);
            return;
        }
        mb_write_multi(start, qty, &frame[7], frame[6]);
        return;
    }

    mb_exception(fc, 1u);
}

static void mb_tick_1ms(void)
{
    unsigned char len;
    unsigned char i;

    if (g_frame_ready != 0u) {
        return; /* previous reply still pending in main */
    }
    if (g_rx_len == 0u) {
        return;
    }
    if (g_gap_ms < 255u) {
        g_gap_ms++;
    }
    if (g_gap_ms < MB_GAP_MS) {
        return;
    }

    /* Snapshot only — handle/TX runs in main between full mux frames. */
    __asm__("sim");
    len = g_rx_len;
    if (len > MB_RX_MAX) {
        len = MB_RX_MAX;
    }
    for (i = 0u; i < len; i++) {
        g_frame[i] = g_rx[i];
    }
    g_frame_len = len;
    g_rx_len = 0u;
    g_gap_ms = 0u;
    g_frame_ready = 1u;
    __asm__("rim");
}

static void mb_service(void)
{
    if (g_frame_ready != 0u) {
        mb_handle_frame(g_frame, g_frame_len);
        g_frame_ready = 0u;
    }
    /* EEPROM after the reply, one slice per pass, so the watchdog refresh
       at the end of the pass is not held off by a full save.
       While main-screen SP preview is up, hold the settings write. */
    ee_service();
}

/* ---- ADC ---- */

static void adc_pins_analog(void)
{
    BIT_CLR(PB_DDR, (1u << 2) | (1u << 3));
    BIT_CLR(PB_CR1, (1u << 2) | (1u << 3));
    BIT_CLR(PB_CR2, (1u << 2) | (1u << 3));
}

static void adc_init(void)
{
    adc_pins_analog();
    ADC_CR1 = 0x00;
    ADC_CR2 = ADC_CR2_ALIGN;
    ADC_CR3 = 0x00;
    ADC_TDRL = (unsigned char)((1u << 2) | (1u << 3));
    ADC_TDRH = 0x00;
    ADC_CR1 = ADC_CR1_ADON;
    spin_n(50u);
}

static unsigned int adc_read_once(unsigned char channel)
{
    unsigned int v;
    unsigned int guard;

    ADC_CSR = (unsigned char)(channel & 0x0Fu);
    ADC_CR1 = (unsigned char)(ADC_CR1 | ADC_CR1_ADON);
    guard = 4000u;
    while ((ADC_CSR & ADC_CSR_EOC) == 0u) {
        if (guard == 0u) {
            return 0u;
        }
        guard--;
    }
    v = (unsigned int)ADC_DRH;
    v = (unsigned int)((v << 8) | (unsigned int)ADC_DRL);
    return v & 0x03FFu;
}

static unsigned int adc_average(unsigned char channel)
{
    unsigned int sum;
    unsigned char i;

    sum = 0u;
    for (i = 0u; i < ADC_AVG_SAMPLES; i++) {
        sum = (unsigned int)(sum + adc_read_once(channel));
        mux_poll(); /* keep digits/LEDs alive during the sample burst */
    }
    return (unsigned int)(sum / ADC_AVG_SAMPLES);
}

static unsigned char therm_lookup(const therm_point_t *table, unsigned int adc,
                                  int *out_tf)
{
    unsigned char i;
    unsigned int a0;
    unsigned int a1;
    int t0;
    int t1;
    long num;
    long den;

    if (adc > table[0].adc || adc < table[THERM_TABLE_LEN - 1].adc) {
        return 0u;
    }
    if (adc == table[0].adc) {
        *out_tf = table[0].tenths_f;
        return 1u;
    }
    if (adc == table[THERM_TABLE_LEN - 1].adc) {
        *out_tf = table[THERM_TABLE_LEN - 1].tenths_f;
        return 1u;
    }
    for (i = 0u; i < (unsigned char)(THERM_TABLE_LEN - 1); i++) {
        a0 = table[i].adc;
        a1 = table[i + 1].adc;
        if (adc <= a0 && adc >= a1) {
            t0 = table[i].tenths_f;
            t1 = table[i + 1].tenths_f;
            if (a0 == a1) {
                *out_tf = t0;
                return 1u;
            }
            num = (long)(a0 - adc) * (long)(t1 - t0);
            den = (long)(a0 - a1);
            *out_tf = (int)(t0 + (int)((num + den / 2L) / den));
            return 1u;
        }
    }
    return 0u;
}

static unsigned char digit_pattern(unsigned char d)
{
    if (d > 9u) {
        return FONT_BLANK;
    }
    return DIGIT_FONT[d];
}

static void show_two_digits(unsigned char v)
{
    unsigned char tens;
    unsigned char ones;

    if (v > 99u) {
        g_pat_d2 = FONT_DASH;
        g_pat_d1 = FONT_DASH;
        return;
    }
    tens = (unsigned char)(v / 10u);
    ones = (unsigned char)(v % 10u);
    g_pat_d2 = (tens == 0u) ? FONT_BLANK : digit_pattern(tens);
    g_pat_d1 = digit_pattern(ones);
}

/* Whole °F → display whole (°F or °C per units_f / param 12). */
static unsigned char disp_whole_f(unsigned char f)
{
    unsigned int c;

    if (g_set.units_f != 0u) {
        return f;
    }
    if (f < 32u) {
        return 0u;
    }
    /* round((F−32)×5/9) */
    c = ((unsigned int)(f - 32u) * 5u + 4u) / 9u;
    if (c > 99u) {
        c = 99u;
    }
    return (unsigned char)c;
}

/* Tenths °F → display whole (°F or °C). */
static unsigned char disp_whole_tf(int tf)
{
    int rounded;

    if (g_set.units_f != 0u) {
        rounded = (tf + 5) / 10;
    } else {
        /* round((tf/10 − 32)×5/9) = round((tf − 320)×5/90) */
        rounded = ((tf - 320) * 5 + 45) / 90;
    }
    if (rounded < 0) {
        return 0u;
    }
    if (rounded > 99) {
        return 99u;
    }
    return (unsigned char)rounded;
}

/* Cool LED7 / Heat LED9 per mode table (main screen only).
   Auto: alternate every 500 ms. Dehum: Cool on 2 s / off 1 s.
   Fan-only: both lamps at ~1/4 luminance via mode_led_dim_mask(). */
static unsigned char mode_led_mask(void)
{
    unsigned int phase;

    switch (g_set.mode) {
    case CTRL_MODE_COOL:
        return LED7_BLUE;
    case CTRL_MODE_HEAT:
        return LED9_RED_HEAT;
    case CTRL_MODE_AUTO:
        phase = (unsigned int)((g_ms / 500u) & 1u);
        return (phase == 0u) ? LED7_BLUE : LED9_RED_HEAT;
    case CTRL_MODE_FAN:
        return 0u;
    case CTRL_MODE_DEHUM:
        phase = (unsigned int)(g_ms % 3000u);
        return (phase < 2000u) ? LED7_BLUE : 0u;
    default:
        return 0u;
    }
}

static unsigned char mode_led_dim_mask(void)
{
    if (g_set.mode == CTRL_MODE_FAN) {
        return (unsigned char)(LED7_BLUE | LED9_RED_HEAT);
    }
    return 0u;
}

/* Fan speed LEDs per CXI / MXLK08 table (main screen; follows 28303 /
   46803 while on). OEM Auto chase was LED4→LED5→LED6, matching
   High→Med→Low (silk opposite an early LED4=Low guess). Ultra-low
   lights all three at ~1/4 luminance via fan_led_dim_mask(). */
static unsigned char fan_led_mask(void)
{
    unsigned int phase;

    switch (g_set.fan) {
    case CTRL_FAN_LOW:
        return LED6_WHITE;
    case CTRL_FAN_MED:
        return LED5_WHITE;
    case CTRL_FAN_HIGH:
        return LED4_WHITE;
    case CTRL_FAN_AUTO:
        phase = (unsigned int)((g_ms / 500u) % 3u);
        if (phase == 0u) {
            return LED4_WHITE; /* High */
        }
        if (phase == 1u) {
            return LED5_WHITE; /* Med */
        }
        return LED6_WHITE; /* Low */
    default:
        /* ultra-low / top / custom / unknown: full-bright speed LED off */
        return 0u;
    }
}

static unsigned char fan_led_dim_mask(void)
{
    if (g_set.fan == CTRL_FAN_ULTRA) {
        return (unsigned char)(LED4_WHITE | LED5_WHITE | LED6_WHITE);
    }
    return 0u;
}

static void refresh_patterns(void)
{
    int tf;
    unsigned char whole;

    if (g_ui == UI_MENU_PARAM) {
        /* Index page: LED4 only. */
        g_pat_led = LED4_WHITE;
        g_pat_led_dim = 0u;
        show_two_digits(g_menu_param);
        return;
    }
    if (g_ui == UI_MENU_VALUE) {
        /* Value page: LED4 + LED5. */
        g_pat_led = (unsigned char)(LED4_WHITE | LED5_WHITE);
        g_pat_led_dim = 0u;
        show_two_digits(g_menu_value);
        return;
    }

    /* Unit off (28301=0): blank digits and all panel LEDs. Menu above
       still works so settings can be edited while the unit is stopped. */
    if (g_set.on_off == 0u) {
        g_pat_led = 0u;
        g_pat_led_dim = 0u;
        g_pat_d2 = FONT_BLANK;
        g_pat_d1 = FONT_BLANK;
        return;
    }

    /* Room marker + Cool/Heat mode LEDs + fan speed LEDs.
       Dim mask: Ultra-low fan LEDs and/or Fan-only Cool+Heat. */
    g_pat_led = (unsigned char)(LED123_BLUE | mode_led_mask() | fan_led_mask());
    g_pat_led_dim = (unsigned char)(mode_led_dim_mask() | fan_led_dim_mask());

    if (g_fan_e0 != 0u) {
        g_pat_d2 = FONT_E;
        g_pat_d1 = digit_pattern(0u);
        return;
    }

    if (g_fault_room != 0u) {
        g_pat_d2 = FONT_P;
        g_pat_d1 = digit_pattern(FAULT_ROOM);
        return;
    }

    if (g_fault_coil != 0u) {
        g_pat_d2 = FONT_P;
        g_pat_d1 = digit_pattern(FAULT_COIL); /* P5 */
        return;
    }

    /* Up/Down preview: show cool SP in Cool, heat SP in Heat. */
    if (g_sp_show != 0u) {
        if (g_set.mode == CTRL_MODE_HEAT) {
            show_two_digits(disp_whole_f(g_set.heat_sp_f));
        } else {
            show_two_digits(disp_whole_f(g_set.cool_sp_f));
        }
        return;
    }

    tf = g_room_tf;
    if (tf < 0) {
        g_pat_d2 = FONT_DASH;
        g_pat_d1 = FONT_DASH;
        return;
    }
    whole = disp_whole_tf(tf);
    show_two_digits(whole);
}

/* ---- DHT22 (AM2302) FW472
   Selectable pin (28508): 0 = CN6/PB0 pin 21, 1 = PROG1 SWIM/PD1 pin 38.
   No external pull-up on the SWIM harness — use STM8 internal pull-up first.
   SWIM: delay CFG_GCR.SWD ~2 s after reset, or skip if Power (PE5) held at
   boot so stm8flash can still attach. Start = 1–2 ms open-drain low, then
   input + internal pull-up. Port D EXTI (EXTI3) armed for PD1 only when that
   pin is selected; bit decode stays TIM2 poll (~50 µs high threshold).
   Unplug DHT from SWIM before flashing; RST required for stm8flash recovery. ---- */

static unsigned int tim2_cnt(void)
{
    unsigned char h1;
    unsigned char h2;
    unsigned char lo;

    do {
        h1 = TIM2_CNTRH;
        lo = TIM2_CNTRL;
        h2 = TIM2_CNTRH;
    } while (h1 != h2);
    return (unsigned int)(((unsigned int)h1 << 8) | (unsigned int)lo);
}

static unsigned char dht_line_read(void)
{
    if (g_dht_pin == DHT_PIN_PB0) {
        return (unsigned char)((PB_IDR >> 0) & 1u);
    }
    return (unsigned char)((PD_IDR >> 1) & 1u);
}

/* Idle: input + internal pull-up; EXTI only on the selected data pin. */
static void dht_line_release(void)
{
    BIT_CLR(PB_CR2, 1u << 0);
    BIT_CLR(PD_CR2, 1u << 1);

    if (g_dht_pin == DHT_PIN_PB0) {
        BIT_CLR(PB_DDR, 1u << 0);
        BIT_SET(PB_CR1, 1u << 0); /* internal pull-up while input */
        BIT_CLR(PB_ODR, 1u << 0);
        BIT_SET(PB_CR2, 1u << 0); /* EXTI Port B — PB0 only */
        return;
    }

    /* PD1: only drive as GPIO after SWD, or while SWIM intentionally left on
       we still configure pull-up but leave EXTI/SWIM alone until SWD. */
    BIT_CLR(PD_DDR, 1u << 1);
    BIT_SET(PD_CR1, 1u << 1); /* internal pull-up while input */
    BIT_CLR(PD_ODR, 1u << 1);
    if (g_swd_done != 0u) {
        BIT_SET(PD_CR2, 1u << 1); /* EXTI Port D (EXTI3) — PD1 only */
    }
}

/* Capture path: input + pull-up, EXTI off so TIM2 edge waits stay tight. */
static void dht_line_release_quiet(void)
{
    if (g_dht_pin == DHT_PIN_PB0) {
        BIT_CLR(PB_CR2, 1u << 0);
        BIT_CLR(PB_DDR, 1u << 0);
        BIT_SET(PB_CR1, 1u << 0);
        BIT_CLR(PB_ODR, 1u << 0);
        return;
    }
    BIT_CLR(PD_CR2, 1u << 1);
    BIT_CLR(PD_DDR, 1u << 1);
    BIT_SET(PD_CR1, 1u << 1);
    BIT_CLR(PD_ODR, 1u << 1);
}

static void dht_line_drive_low(void)
{
    /* Open-drain low (1-wire style). */
    if (g_dht_pin == DHT_PIN_PB0) {
        BIT_CLR(PB_CR2, 1u << 0);
        BIT_CLR(PB_ODR, 1u << 0);
        BIT_CLR(PB_CR1, 1u << 0); /* open-drain */
        BIT_SET(PB_DDR, 1u << 0);
        BIT_CLR(PB_ODR, 1u << 0);
        return;
    }
    BIT_CLR(PD_CR2, 1u << 1);
    BIT_CLR(PD_ODR, 1u << 1);
    BIT_CLR(PD_CR1, 1u << 1); /* open-drain */
    BIT_SET(PD_DDR, 1u << 1);
    BIT_CLR(PD_ODR, 1u << 1);
}

/* Wait until data line == level or TIM2 timeout. Returns 1 on success.
   Also aborts if TIM2 CNTR never advances (wrong register map / clock),
   so a dead timer cannot hang the main loop and starve Modbus forever. */
static unsigned char dht_wait_level(unsigned char level, unsigned int timeout_ticks)
{
    unsigned int t0;
    unsigned int last;
    unsigned int guard;
    unsigned int now;

    t0 = tim2_cnt();
    last = t0;
    guard = 0u;
    while (dht_line_read() != level) {
        now = tim2_cnt();
        if ((unsigned int)(now - t0) >= timeout_ticks) {
            return 0u;
        }
        if (now != last) {
            last = now;
            guard = 0u;
        } else {
            /* Frozen CNTR for many spins → TIM2 not counting. */
            guard++;
            if (guard >= 20000u) {
                return 0u;
            }
        }
    }
    return 1u;
}

static void dht_exti_sensitivity_init(void)
{
    /* Port B + Port D: both edges (shared per port; DHT is the user). */
    EXTI_CR1 = (unsigned char)((EXTI_CR1 & (unsigned char)~EXTI_CR1_P1IS_MASK)
                               | EXTI_CR1_P1IS_BOTH);
    EXTI_CR1 = (unsigned char)((EXTI_CR1 & (unsigned char)~EXTI_CR1_P3IS_MASK)
                               | EXTI_CR1_P3IS_BOTH);
}

static void dht_apply_swd(void)
{
    CFG_GCR = (unsigned char)(CFG_GCR | CFG_GCR_SWD);
    g_swd_done = 1u;
    /* Fresh ≥2 s quiet after SWIM→GPIO before first DHT start pulse. */
    g_dht_last_ms = g_ms;
    dht_line_release();
}

/* Delayed SWD, or never if Power was held at boot (debugger attach). */
static void dht_swd_service(void)
{
    if (g_swd_done != 0u) {
        return;
    }
    if (g_swd_skip != 0u) {
        return;
    }
    if (g_dht_pin != DHT_PIN_PD1) {
        return;
    }
    if (g_ms < DHT_SWD_DELAY_MS) {
        return;
    }
    dht_apply_swd();
}

void portb_isr(void) __interrupt(PORTB_IRQ)
{
    /* DHT on PB0 only — other Port B pins must keep CR2 clear for EXTI. */
    if (g_dht_pin == DHT_PIN_PB0) {
        if (g_dht_exti_edges < 65535u) {
            g_dht_exti_edges++;
        }
    }
}

void portd_isr(void) __interrupt(PORTD_IRQ)
{
    /* EXTI3 / Port D: PD1 DHT only. PD0/2/4/5/6 must not enable input EXTI. */
    if (g_dht_pin == DHT_PIN_PD1) {
        if (g_dht_exti_edges < 65535u) {
            g_dht_exti_edges++;
        }
    }
}

static void dht22_init(void)
{
    TIM1_CCER1 = 0x00;
    TIM1_CCER2 = 0x00;
    TIM1_BKR = 0x00;

    /* TIM2 free-running: HSE 11.0592 MHz / 16 ≈ 691 kHz (~1.45 µs). */
    TIM2_CR1 = 0x00;
    TIM2_PSCR = 4u;
    TIM2_ARRH = 0xFFu;
    TIM2_ARRL = 0xFFu;
    TIM2_CNTRH = 0x00;
    TIM2_CNTRL = 0x00;
    TIM2_EGR = TIM2_EGR_UG;
    TIM2_CR1 = TIM2_CR1_CEN;

    if (g_dht_pin != DHT_PIN_PB0) {
        g_dht_pin = DHT_PIN_PD1;
    }
    g_swd_done = 0u;
    /* g_swd_skip set in main() from Power held at boot, before this call. */

    dht_exti_sensitivity_init();
    /* Do NOT set CFG_GCR.SWD here — dht_swd_service() after ~2 s, unless
       Power-held skip leaves SWIM for stm8flash. */
    dht_line_release();

    g_dht_last_ms = g_ms;
    g_dht_fault = 1u; /* until first good read */
    g_dht_fail_streak = 0u;
    g_dht_fail_count = 0u;
    g_dht_ok_count = 0u;
    g_dht_fail_noresp = 0u;
    g_dht_fail_csum = 0u;
    g_dht_fail_bits = 0u;
    g_dht_exti_edges = 0u;
    g_dht_humid_x10 = 0u;
    g_dht_temp_tf = 0;
    g_dht_dew_tf = 0;
    g_dht_valid = 0u;
    g_dht_last_bits = 0u;
    g_dht_bit_i = 0u;
}

static void dht22_on_fail(unsigned char reason)
{
    g_dht_last_bits = g_dht_bit_i;
    if (g_dht_fail_count < 65535u) {
        g_dht_fail_count++;
    }
    if (reason == DHT_FAIL_NORESP) {
        if (g_dht_fail_noresp < 65535u) {
            g_dht_fail_noresp++;
        }
    } else if (reason == DHT_FAIL_BITS) {
        if (g_dht_fail_bits < 65535u) {
            g_dht_fail_bits++;
        }
    } else if (reason == DHT_FAIL_CSUM) {
        if (g_dht_fail_csum < 65535u) {
            g_dht_fail_csum++;
        }
    }
    if (g_dht_fail_streak < 255u) {
        g_dht_fail_streak++;
    }
    if (g_dht_fail_streak >= DHT_FAULT_STREAK) {
        g_dht_fault = 1u;
        g_dht_valid = 0u;
        if (g_set.mode == CTRL_MODE_DEHUM) {
            g_set.mode = CTRL_MODE_COOL;
            settings_mark_dirty();
        }
    }
    dht_line_release();
}

static void dht22_on_ok(const dht22_sample_t *s)
{
    g_dht_last_bits = 40u;
    g_dht_humid_x10 = s->humid_x10;
    g_dht_temp_tf = s->temp_tf;
    g_dht_dew_tf = dht22_dewpoint_tf(s->temp_tf, s->humid_x10);
    g_dht_valid = 1u;
    g_dht_fail_streak = 0u;
    g_dht_fault = 0u;
    if (g_dht_ok_count < 65535u) {
        g_dht_ok_count++;
    }
    dht_line_release();
}

/* After start release: poll presence + 40 bit high-widths with TIM2. */
static unsigned char dht_capture_bits(void)
{
    unsigned char i;
    unsigned int t0;
    unsigned int hi;

    g_dht_bit_i = 0u;

    /* Pull-up should already be high; sensor then: ~80 µs low, ~80 µs high. */
    if (dht_wait_level(1u, DHT_WAIT_RESP_T) == 0u) {
        return 0u;
    }
    if (dht_wait_level(0u, DHT_WAIT_RESP_T) == 0u) {
        return 0u;
    }
    if (dht_wait_level(1u, DHT_WAIT_RESP_T) == 0u) {
        return 0u;
    }

    for (i = 0u; i < 40u; i++) {
        /* Each bit: ~50 µs low, then high ~28 µs (0) or ~70 µs (1). */
        if (dht_wait_level(0u, DHT_WAIT_BIT_T) == 0u) {
            g_dht_bit_i = i;
            return 0u;
        }
        if (dht_wait_level(1u, DHT_WAIT_BIT_T) == 0u) {
            g_dht_bit_i = i;
            return 0u;
        }
        t0 = tim2_cnt();
        if (dht_wait_level(0u, DHT_WAIT_BIT_T) == 0u) {
            g_dht_bit_i = i;
            return 0u;
        }
        hi = (unsigned int)(tim2_cnt() - t0);
        g_dht_hi_one[i] = (hi >= (unsigned int)DHT_BIT1_TICKS) ? 1u : 0u;
        g_dht_bit_i = (unsigned char)(i + 1u);
    }
    return 1u;
}

static void dht22_poll(void)
{
    unsigned int now;
    unsigned int t0;
    unsigned char bytes[5];
    dht22_sample_t sample;
    unsigned char rc;

    /* PD1 needs SWD before GPIO start pulses; Power-hold leaves SWIM for flash. */
    if (g_dht_pin == DHT_PIN_PD1) {
        if (g_swd_skip != 0u) {
            return;
        }
        if (g_swd_done == 0u) {
            return;
        }
    }

    now = g_ms;
    if ((unsigned int)(now - g_dht_last_ms) < DHT_INTERVAL_MS) {
        return;
    }
    g_dht_last_ms = now;

    /* Host start: 1–2 ms open-drain low (mux kept alive). */
    dht_line_drive_low();
    t0 = g_ms;
    while ((unsigned int)(g_ms - t0) < DHT_START_MS) {
        tick_service();
        mux_poll();
    }
    dht_line_release_quiet();

    /* Immediate tight poll — sensor answers within tens of µs. */
    if (dht_capture_bits() == 0u) {
        if (g_dht_bit_i == 0u) {
            dht22_on_fail(DHT_FAIL_NORESP);
        } else {
            dht22_on_fail(DHT_FAIL_BITS);
        }
        return;
    }

    dht22_bits_to_bytes(g_dht_hi_one, bytes);
    rc = dht22_decode(bytes, &sample);
    if (rc == DHT22_OK) {
        dht22_on_ok(&sample);
    } else {
        /* Full 40 bits but bad checksum / range — still report 40. */
        g_dht_bit_i = 40u;
        dht22_on_fail(DHT_FAIL_CSUM);
    }
}

static unsigned char dht_ok_for_dehum(void)
{
    return (g_dht_fault == 0u && g_dht_valid != 0u) ? 1u : 0u;
}

static void mode_cycle_next(void)
{
    unsigned char m;

    m = g_set.mode;
    for (;;) {
        m = (unsigned char)((m + 1u) % 5u);
        if (m == CTRL_MODE_DEHUM && dht_ok_for_dehum() == 0u) {
            continue; /* M skips dehumidify without valid DHT22 */
        }
        break;
    }
    if (g_set.mode != m) {
        g_set.mode = m;
        settings_mark_dirty();
    }
}

/* ---- Valve relay: PB4 / package pin 17 → ULN IN3 → RLY1 ----
   ULN2003A sinks the coil: MCU high → relay on → valve powered.
   Climate open/close + freeze/faults live in firmware/control. */

static void valve_drive(unsigned char on)
{
    if (on != 0u) {
        BIT_SET(PB_ODR, 1u << 4); /* PB4 / pin 17 high */
    } else {
        BIT_CLR(PB_ODR, 1u << 4);
    }
}

static void ctrl_fill_in(ctrl_in_t *in)
{
    in->on_off = g_set.on_off;
    in->mode = g_set.mode;
    in->fan = g_set.fan;
    in->room_tf = g_room_tf;
    in->coil_tf = g_coil_tf;
    in->cool_sp_f = g_set.cool_sp_f;
    in->heat_sp_f = g_set.heat_sp_f;
    in->valve_fitted = g_set.valve_fitted;
    in->fault_room = g_fault_room;
    in->fault_coil = g_fault_coil;
    in->ovrd_en = g_ovrd_en;
    in->ovrd_valve = g_ovrd_valve;
    in->ovrd_fan_rpm = g_ovrd_fan_rpm;
    in->open_thresh_tf = g_open_thresh_tf;
    in->close_thresh_tf = g_close_thresh_tf;
    in->close_delay_s = g_close_delay_s;
    in->min_on_s = g_valve_min_on_s;
    in->min_off_s = g_valve_min_off_s;
    in->fan_min_rpm = g_set.fan_min_rpm;
    in->fan_max_rpm = g_set.fan_max_rpm;
    in->custom_rpm = g_set.custom_rpm;
    in->fan_meas_rpm = g_fan_meas_rpm;
    in->kp_x100 = g_kp_x100;
    in->ti_s = g_ti_s;
    in->td_s = g_td_s;
    in->pid_interval_s = g_pid_interval_s;
    in->gain_ref_f = g_gain_ref_f;
    in->coil_on_f = g_coil_on_f;
    in->coil_off_f = g_coil_off_f;
    in->fan_min_run_s = g_fan_min_run_s;
    in->comfort_floor_f = g_set.comfort_floor;
    in->humid_x10 = g_dht_humid_x10;
    in->humid_tgt = g_set.humid_tgt;
    in->humid_band = g_humid_band;
    in->dehum_floor_f = g_dehum_floor_f;
    in->dew_tf = g_dht_dew_tf;
    in->dew_margin_tf = g_dew_margin_tf;
    in->humid_valid = g_dht_valid;
    in->fault_dht = g_dht_fault;
}

static void ctrl_apply_outputs(void)
{
    unsigned int prev_tgt;

    valve_drive(g_ctrl.valve_on);

    /* Mirror override timeout into Modbus 28501. */
    if (g_ovrd_en != 0u && g_ctrl.ovrd_remain_s == 0u) {
        g_ovrd_en = 0u;
    }

    prev_tgt = g_fan_target_rpm;
    if (g_ctrl.fan_run != 0u && g_set.on_off != 0u) {
        g_fan_target_rpm = g_ctrl.fan_target_rpm;
        if (g_fan_run == 0u || prev_tgt != g_fan_target_rpm) {
            if (g_fan_run == 0u) {
                g_fan_arm_ms = g_ms; /* 3 s grace before E0 can set */
            }
            g_fan_run = 1u;
            g_fan_e0 = 0u;
            g_fan_integ = 0;
            fan_set_duty(fan_seed_duty(g_fan_target_rpm));
        }
    } else {
        if (g_fan_run != 0u) {
            g_fan_run = 0u;
            g_fan_target_rpm = 0u;
            g_fan_integ = 0;
            fan_set_duty(0u);
        }
    }
}

static void valve_init(void)
{
    ctrl_in_t def;

    /* outputs_safe already set PB4 / pin 17 push-pull low (relay off). */
    BIT_CLR(PB_ODR, 1u << 4);
    BIT_SET(PB_CR1, 1u << 4);
    BIT_SET(PB_DDR, 1u << 4);

    ctrl_init(&g_ctrl);
    ctrl_in_defaults(&def);
    g_ovrd_en = 0u;
    g_ovrd_valve = 0u;
    g_ovrd_fan_rpm = 0u;
    g_open_thresh_tf = def.open_thresh_tf;
    g_close_thresh_tf = def.close_thresh_tf;
    g_close_delay_s = def.close_delay_s;
    /* Defaults are 300 s. A saved climate image may replace them at boot. */
    g_valve_min_on_s = def.min_on_s;
    g_valve_min_off_s = def.min_off_s;
    g_kp_x100 = def.kp_x100;
    g_ti_s = def.ti_s;
    g_td_s = def.td_s;
    g_pid_interval_s = def.pid_interval_s;
    g_gain_ref_f = def.gain_ref_f;
    g_coil_on_f = def.coil_on_f;
    g_coil_off_f = def.coil_off_f;
    g_fan_min_run_s = def.fan_min_run_s;
    g_humid_band = def.humid_band;
    g_dehum_floor_f = def.dehum_floor_f;
    g_dew_margin_tf = def.dew_margin_tf;
    g_ctrl_last_ms = g_ms;
    g_pe2_live_shadow = 0u;
    g_verbosity = 0u; /* 0 compact; 1 extras; 2 + PB7 soft-UART */
    {
        unsigned char i;
        for (i = 0u; i < DBG_RING_N; i++) {
            g_dbg_ring[i] = 0u;
        }
    }
    g_dbg_ring_i = 0u;
    g_dbg_seq = 0u;
    g_dbg_last_vw = 0u;
    g_dbg_last_fw = 0u;
    g_dbg_have_last = 0u;
}

/* 1 s control tick: climate valve, freeze, faults, PI fan target. */
static void control_tick(void)
{
    unsigned int now;
    unsigned int elapsed;
    ctrl_in_t in;

    now = g_ms;
    elapsed = (unsigned int)(now - g_ctrl_last_ms);
    if (elapsed < 1000u) {
        return;
    }
    g_ctrl_last_ms = (unsigned int)(g_ctrl_last_ms + 1000u);
    if (elapsed >= 2000u) {
        g_ctrl_last_ms = now;
    }

    g_pe2_live_shadow = g_pe2_live;
    ctrl_fill_in(&in);
    ctrl_tick_1s(&g_ctrl, &in);
    ctrl_tick_pid(&g_ctrl, &in);
    ctrl_apply_outputs();
    dbg_trace_control(); /* Modbus ring + optional PB7 line on why change */
}

/* ---- Fan PWM (TIM3 CH1 PD2 / pin 39 active low) + tach (PE2 / pin 34) ---- */

/* duty_t = tenths of percent of PD2 *low* time (fan drive through IC3).
   0 = idle high; 1000 = fully low. Published on 46912. */
static void fan_set_duty(unsigned int duty_t)
{
    unsigned int ccr;

    if (duty_t > 1000u) {
        duty_t = 1000u;
    }
    g_fan_duty_t = duty_t;
    if (g_fan_run == 0u || duty_t == 0u) {
        TIM3_CCER1 = 0x00;
        BIT_SET(PD_DDR, 1u << 2);
        BIT_SET(PD_CR1, 1u << 2);
        BIT_SET(PD_ODR, 1u << 2); /* idle high = inactive */
        return;
    }
    /* Reclaim PD2 / pin 39 for TIM3 after any GPIO idle. */
    BIT_SET(PD_DDR, 1u << 2);
    BIT_SET(PD_CR1, 1u << 2);
    ccr = (unsigned int)(((unsigned long)duty_t * (FAN_PWM_ARR + 1u)) / 1000u);
    if (ccr > FAN_PWM_ARR) {
        ccr = FAN_PWM_ARR;
    }
    if (ccr == 0u) {
        ccr = 1u;
    }
    TIM3_CCR1H = (unsigned char)(ccr >> 8);
    TIM3_CCR1L = (unsigned char)(ccr & 0xFFu);
    /* PWM mode 1 + CC1P: CNT<CCR → low (drive). Higher CCR → more drive. */
    TIM3_CCER1 = (unsigned char)(TIM3_CCER_CC1E | TIM3_CCER_CC1P);
    TIM3_EGR = TIM3_EGR_UG; /* load preloaded CCR now */
}

static unsigned int fan_seed_lerp(unsigned int rpm, unsigned int r0, unsigned int r1,
                                unsigned int d0, unsigned int d1)
{
    unsigned int span;

    if (r1 <= r0) {
        return d0;
    }
    span = (unsigned int)(r1 - r0);
    if (d1 >= d0) {
        return (unsigned int)(d0 + (((unsigned long)(rpm - r0) * (unsigned long)(d1 - d0)) / span));
    }
    return (unsigned int)(d0 - (((unsigned long)(rpm - r0) * (unsigned long)(d0 - d1)) / span));
}

static unsigned int fan_seed_duty(unsigned int rpm)
{
    if (rpm < g_set.fan_min_rpm) {
        rpm = g_set.fan_min_rpm;
    }
    if (rpm > g_set.fan_max_rpm) {
        rpm = g_set.fan_max_rpm;
    }
    /* Measured seeds: 500 / 1000 / 1300 / 1600. Auto targets interpolate. */
    if (rpm <= 500u) {
        return g_fan_seed_ultra;
    }
    if (rpm <= 1000u) {
        return fan_seed_lerp(rpm, 500u, 1000u, g_fan_seed_ultra, g_fan_seed_low);
    }
    if (rpm <= 1300u) {
        return fan_seed_lerp(rpm, 1000u, 1300u, g_fan_seed_low, g_fan_seed_med);
    }
    if (rpm >= 1600u) {
        return g_fan_seed_high;
    }
    return fan_seed_lerp(rpm, 1300u, 1600u, g_fan_seed_med, g_fan_seed_high);
}

static void fan_apply_mode(void)
{
    unsigned int rpm;

    if (g_set.on_off == 0u) {
        g_fan_run = 0u;
        g_fan_target_rpm = 0u;
        g_fan_integ = 0;
        g_fan_e0 = 0u;
        fan_set_duty(0u);
        return;
    }

    switch (g_set.fan) {
    case 1u: rpm = 500u; break;           /* ultra-low */
    case 2u: rpm = 1000u; break;          /* low */
    case 3u: rpm = 1300u; break;          /* medium */
    case 4u: rpm = 1600u; break;          /* high */
    case 5u: rpm = g_set.fan_max_rpm; break; /* top */
    case 6u: rpm = 1000u; break;          /* auto stub → low until PID climate */
    case 7u: rpm = g_set.custom_rpm; break;
    default: rpm = 500u; break;
    }
    if (rpm < g_set.fan_min_rpm) {
        rpm = g_set.fan_min_rpm;
    }
    if (rpm > g_set.fan_max_rpm) {
        rpm = g_set.fan_max_rpm;
    }
    g_fan_target_rpm = rpm;
    if (g_fan_run == 0u) {
        g_fan_arm_ms = g_ms; /* 3 s grace before E0 can set */
    }
    g_fan_run = 1u;
    g_fan_e0 = 0u;
    g_fan_integ = 0;
    fan_set_duty(fan_seed_duty(rpm));
}

static void fan_init(void)
{
    /* TIM3 PWM ~2.5 kHz on PD2. (Tach period uses TIM4 g_ms — TIM2 was
       rejecting every edge when CNTR stayed flat, so 46914 stayed 0.) */
    BIT_SET(PD_DDR, 1u << 2);
    BIT_SET(PD_CR1, 1u << 2);
    BIT_SET(PD_ODR, 1u << 2);
    TIM3_CR1 = 0x00;
    TIM3_PSCR = 3; /* /8 */
    TIM3_ARRH = (unsigned char)(FAN_PWM_ARR >> 8);
    TIM3_ARRL = (unsigned char)(FAN_PWM_ARR & 0xFFu);
    /* CCMR1: OC1M=110 PWM mode 1, OC1PE=1 */
    TIM3_CCMR1 = 0x68;
    TIM3_CCR1H = 0x00;
    TIM3_CCR1L = 0x00;
    TIM3_CCER1 = 0x00;
    TIM3_CR1 = (unsigned char)(TIM3_CR1_ARPE | TIM3_CR1_CEN);
    TIM3_EGR = TIM3_EGR_UG;

    /* PE2 tach input via IC4. True open-drain: no internal pull-up;
       board has 10 kΩ to +5 V. Poll-only — no Port-E EXTI. */
    BIT_CLR(PE_DDR, 1u << 2);
    BIT_CLR(PE_CR1, 1u << 2);
    BIT_CLR(PE_CR2, 1u << 2);
    EXTI_CR2 = (unsigned char)(EXTI_CR2 & 0xFCu);

    g_tach_period_ms = 0u;
    g_tach_avg_sum = 0u;
    g_tach_avg_n = 0u;
    g_tach_pub_sum = 0u;
    g_tach_pub_n = 0u;
    g_tach_half_ms = 0u;
    g_tach_have_half = 0u;
    g_tach_last_ms = g_ms;
    g_pe2_live = (unsigned char)(((PE_IDR & 0x04u) != 0u) ? 1u : 0u);
    g_tach_lvl = g_pe2_live;
    g_tach_edge_ms = g_ms;
    g_tach_edges = 0u;
    g_tach_ready = 1u;
    g_fan_duty_t = 0u;
    g_fan_meas_rpm = 0u;
    g_tach_hz_x10 = 0u;
    g_fan_e0 = 0u;
    g_fan_run = 0u;
    g_fan_arm_ms = g_ms;
    g_fan_integ = 0;
    g_fan_last_ms = g_ms;
    fan_tune_load();
    ee_boot_wait();
    fan_apply_mode();
}

/* Any PE2 level change: count it, pair half-periods in milliseconds
   (polarity-agnostic). g_ms comes from proven TIM4. */
static void tach_on_pe2_level(unsigned char lvl)
{
    unsigned int now_ms;
    unsigned int dt_ms;

    if (lvl == g_tach_lvl) {
        return;
    }
    g_tach_lvl = lvl;
    if (g_tach_edges < 0xFFFEu) {
        g_tach_edges++;
    }
    now_ms = g_ms;
    dt_ms = (unsigned int)(now_ms - g_tach_last_ms);
    g_tach_last_ms = now_ms;
    g_tach_edge_ms = now_ms;
    if (dt_ms == 0u) {
        return; /* sub-ms bounce */
    }
    if (g_tach_have_half != 0u) {
        unsigned int per;

        per = (unsigned int)(g_tach_half_ms + dt_ms);
        g_tach_period_ms = per;
        g_tach_have_half = 0u;
        /* Average several whole-ms periods. A single 5 ms Low period
           jumps 833/1000/1250 rpm when the 1 ms tick slips by one. */
        if (per >= TACH_PER_MIN_MS && per <= TACH_PER_MAX_MS) {
            g_tach_avg_sum = (unsigned int)(g_tach_avg_sum + per);
            if (g_tach_avg_n < 0xFFu) {
                g_tach_avg_n++;
            }
            if (g_tach_avg_n >= g_fan_tach_avg_n) {
                g_tach_pub_sum = g_tach_avg_sum;
                g_tach_pub_n = g_tach_avg_n;
                g_tach_avg_sum = 0u;
                g_tach_avg_n = 0u;
            }
        }
    } else {
        g_tach_half_ms = dt_ms;
        g_tach_have_half = 1u;
    }
}

static void fan_loop(void)
{
    unsigned int now;
    unsigned int age;
    unsigned int armed_age;
    unsigned int per;
    unsigned int avg_sum;
    unsigned char avg_n;
    unsigned int hz_x10;
    unsigned int rpm;
    int err;
    int duty;
    long duty_l;

    now = g_ms;
    if ((unsigned int)(now - g_fan_last_ms) < g_fan_loop_ms) {
        return;
    }
    g_fan_last_ms = now;

    per = g_tach_period_ms;
    avg_sum = g_tach_pub_sum;
    avg_n = g_tach_pub_n;
    age = (unsigned int)(now - g_tach_edge_ms);
    armed_age = (unsigned int)(now - g_fan_arm_ms);
    if (age < FAN_E0_MS) {
        if (avg_n != 0u && avg_sum != 0u) {
            /* rpm = 5000 * n / sum_ms. Eight 5 ms periods → 1000 rpm. */
            hz_x10 = (unsigned int)((10000ul * (unsigned long)avg_n) / (unsigned long)avg_sum);
            if (hz_x10 > 20000u) {
                hz_x10 = 20000u;
            }
            g_tach_hz_x10 = hz_x10;
            rpm = (unsigned int)((5000ul * (unsigned long)avg_n) / (unsigned long)avg_sum);
            g_fan_meas_rpm = rpm;
        } else if (per != 0u) {
            /* Spin-up: publish the first periods until the window fills. */
            hz_x10 = (unsigned int)(10000u / per);
            if (hz_x10 > 20000u) {
                hz_x10 = 20000u;
            }
            g_tach_hz_x10 = hz_x10;
            rpm = (unsigned int)((hz_x10 * 5u) / 10u); /* Hz×5 */
            g_fan_meas_rpm = rpm;
        }
        if (g_fan_meas_rpm != 0u) {
            /* Clear E0 whenever tach proves itself — even if climate
               has since dropped fan_run (old code required fan_run and
               left E0 stuck until reboot / Power). */
            if (g_fan_e0 != 0u) {
                g_fan_e0 = 0u;
                g_fan_integ = 0;
                refresh_patterns();
                if (g_fan_run != 0u) {
                    fan_set_duty(fan_seed_duty(g_fan_target_rpm));
                }
                return;
            }
        }
        /* Edges seen (age fresh) but no full period yet — not E0. */
    } else {
        g_tach_hz_x10 = 0u;
        g_fan_meas_rpm = 0u;
        g_tach_avg_sum = 0u;
        g_tach_avg_n = 0u;
        g_tach_pub_sum = 0u;
        g_tach_pub_n = 0u;
        /* Arm grace: after Power / fan start, wait FAN_E0_MS before
           latching E0 so a stale silent window (or spin-up) does not
           false-trip when tach is already present or about to be. */
        if (g_fan_run != 0u && armed_age >= FAN_E0_MS) {
            g_fan_e0 = 1u;
            g_fan_integ = 0;
            fan_set_duty(0u);
            refresh_patterns();
            return;
        }
    }

    if (g_fan_run == 0u || g_fan_e0 != 0u) {
        return;
    }

    err = (int)g_fan_target_rpm - (int)g_fan_meas_rpm;
    /* Near setpoint: bleed integral so a wound-down I-term cannot pin
       duty at the floor forever while rpm still matches (bench case). */
    if (err > -(int)g_fan_err_dead && err < (int)g_fan_err_dead) {
        if (g_fan_integ > 200) {
            g_fan_integ -= 200;
        } else if (g_fan_integ < -200) {
            g_fan_integ += 200;
        } else {
            g_fan_integ = 0;
        }
    } else {
        g_fan_integ += err;
        if (g_fan_integ > 20000) {
            g_fan_integ = 20000;
        }
        if (g_fan_integ < -20000) {
            g_fan_integ = -20000;
        }
    }
    /* Absolute PI: feedforward from target + P + I (not incremental).
       P uses Kp×100 so 28421=25 means 0.25 tenth-% per rpm.
       STM8 int is 16-bit, so the sum is formed in long. */
    duty_l = (long)fan_seed_duty(g_fan_target_rpm)
           + (((long)g_fan_kp_x100 * (long)err) / 100L);
    if (g_fan_ki_div != 0u) {
        duty_l += (long)(g_fan_integ / (int)g_fan_ki_div);
    }
    if (duty_l < (long)g_fan_duty_min) {
        duty_l = (long)g_fan_duty_min;
    }
    if (duty_l > 1000L) {
        duty_l = 1000L;
    }
    duty = (int)duty_l;
    if (g_fan_slew_t != 0u) {
        int prev;
        int step;

        prev = (int)g_fan_duty_t;
        step = duty - prev;
        if (step > (int)g_fan_slew_t) {
            duty = prev + (int)g_fan_slew_t;
        } else if (step < -(int)g_fan_slew_t) {
            duty = prev - (int)g_fan_slew_t;
        }
        if (duty < (int)g_fan_duty_min) {
            duty = (int)g_fan_duty_min;
        }
        if (duty > 1000) {
            duty = 1000;
        }
    }
    fan_set_duty((unsigned int)duty);
}

static void sample_sensors(void)
{
    unsigned int adc;
    int tf;
    unsigned char therm_ok;
    unsigned char dht_ok;
    unsigned char fault_room;

    adc = adc_average(ADC_CH_ROOM);
    g_room_adc = adc;
    therm_ok = 0u;
    if (therm_lookup(THERM_ROOM, adc, &tf)) {
        g_therm_room_tf = tf;
        therm_ok = 1u;
    } else {
        g_therm_room_tf = 0;
    }

    /* Param 21: 0 = thermistor, 1 = DHT22.
       A healthy DHT22 used as the room source does not raise P4 when
       the room thermistor is missing. If the DHT22 fails, fall back to
       the thermistor. P4 only when the remaining room reading is bad. */
    dht_ok = (g_dht_valid != 0u && g_dht_fault == 0u) ? 1u : 0u;
    ctrl_select_room(g_set.room_src, therm_ok, g_therm_room_tf,
                     dht_ok, g_dht_temp_tf, &g_room_tf, &fault_room);
    g_fault_room = (fault_room != 0u) ? FAULT_ROOM : 0u;

    adc = adc_average(ADC_CH_COIL);
    g_coil_adc = adc;
    if (therm_lookup(THERM_COIL, adc, &tf)) {
        g_coil_tf = tf;
        g_fault_coil = 0u;
    } else {
        g_fault_coil = FAULT_COIL;
        g_coil_tf = 0;
    }

    refresh_patterns();
}

/* ---- IR remote (PE0 / pin 36) ---- */

static unsigned char ir_pe0(void)
{
    return (unsigned char)(((PE_IDR & (1u << 0)) != 0u) ? 1u : 0u);
}

static void ir_init(void)
{
    /* Input; board pull-up keeps idle high (learn-era). No Port-E EXTI. */
    BIT_CLR(PE_DDR, 1u << 0);
    BIT_CLR(PE_CR1, 1u << 0); /* FW436: match np=55 learn path (no int. pull-up) */
    BIT_CLR(PE_CR2, 1u << 0);
    g_ir_prev_pe0 = ir_pe0();
    g_ir_busy = 0u;
    g_ir_learn = 0u;
    g_ir_last_cmd = 0u;
    g_ir_last_addr = 0u;
    g_ir_status = IR_STS_IDLE;
    g_ir_frames = 0u;
    g_ir_last_key = 0xFFu;
    g_ir_have_last = 0u;
    g_ir_npulses = 0u;
    g_ir_npulses_pub = 0u;
    g_ir_ovf = 0u;
    g_ir_fail = IR_FAIL_NONE;
    g_ir_dbg_a = 0u;
    g_ir_dbg_b = 0u;
    g_ir_false_starts = 0u;
    g_ir_bits_got = 0u;
    g_ir_max_space_u100 = 0u;
    g_ir_dump_base = 0u;
    /* Keep g_ir_raw_arm — armed across SWIM reset only if we clear it here.
       Clear on init so a stale arm cannot stick after reboot. */
    g_ir_raw_arm = 0u;
    g_ir_gree_ok = 0u;
    {
        unsigned char zi;
        for (zi = 0u; zi < IR_PULSE_MAX; zi++) {
            g_ir_pulses[zi] = 0u;
            g_ir_pulses_pub[zi] = 0u;
        }
        for (zi = 0u; zi < 8u; zi++) {
            g_ir_gree[zi] = 0u;
            g_ir_gree_pub[zi] = 0u;
        }
    }
    g_ir_gree_have_prev = 0u;
    g_ir_gree_rx_prev = 0u;
    g_ir_saw_use_f = 0u;
    g_ir_units_ms = 0u;
    g_ir_temp_dir = 0u;
    g_ir_last_temp_ms = 0u;
}

/* Freeze live capture into Modbus-visible pub buffers (atomic vs next press). */
static void ir_publish_capture(void)
{
    unsigned char i;
    unsigned char min_np;

    for (i = 0u; i < g_ir_npulses && i < IR_PULSE_MAX; i++) {
        g_ir_pulses_pub[i] = g_ir_pulses[i];
    }
    g_ir_npulses_pub = g_ir_npulses;
    for (i = 0u; i < 8u; i++) {
        /* Clear pub Gree when this burst did not decode — no stale block2. */
        g_ir_gree_pub[i] = (g_ir_gree_ok != 0u) ? g_ir_gree[i] : 0u;
    }
    /* Raw arm: any edge train counts (C/F / short); else need ≥MIN. */
    min_np = (g_ir_raw_arm != 0u) ? 1u : IR_NPULSES_MIN;
    if (g_ir_npulses >= min_np && g_ir_frames < 65535u) {
        g_ir_frames++;
    }
}

/* Wait until PE0 == level or TIM2 timeout. Returns 1 on success.
   Quiet wait (no mux) — PE1 during capture couples into PE0 (FW437) and
   sparse mux_poll looked like slow digit scan (FW446). Capture blanks
   the panel instead; UART RX IRQ stays on. */
static unsigned int  g_ir_budget_last;
static unsigned long g_ir_budget_used;

static void ir_budget_begin(void)
{
    g_ir_budget_last = tim2_cnt();
    g_ir_budget_used = 0UL;
}

static unsigned char ir_budget_expired(void)
{
    unsigned int now;

    now = tim2_cnt();
    g_ir_budget_used += (unsigned long)(unsigned int)(now - g_ir_budget_last);
    g_ir_budget_last = now;
    return (g_ir_budget_used >= IR_T_CAP) ? 1u : 0u;
}

static unsigned char ir_wait_level(unsigned char level, unsigned int timeout_ticks)
{
    unsigned int t0;
    unsigned int now;

    if (ir_budget_expired() != 0u) {
        return 0u;
    }
    t0 = tim2_cnt();
    while (ir_pe0() != level) {
        now = tim2_cnt();
        if ((unsigned int)(now - t0) >= timeout_ticks) {
            return 0u;
        }
        if (ir_budget_expired() != 0u) {
            return 0u;
        }
    }
    return 1u;
}

/* Wait for next PE0 falling edge (AGC/glitch → real leader). */
static unsigned char ir_wait_fall_retry(void)
{
    unsigned char n;

    if (ir_pe0() == 0u) {
        (void)ir_wait_level(1u, IR_T_GAP_IDLE);
    }
    for (n = 0u; n < IR_RETRY_CHUNKS; n++) {
        if (ir_wait_level(0u, IR_T_RETRY_CHUNK) != 0u) {
            return 1u;
        }
    }
    return 0u;
}

static void ir_apply_cmd(unsigned char cmd, unsigned char is_repeat);
static void ir_apply_gree(const unsigned char *st);
static unsigned char ir_decode_gree(void);
static void ir_sp_preview_open(void);
static void ir_seed_baseline_from_unit(void);

static void ir_fail(unsigned char reason)
{
    g_ir_fail = reason;
    /* Soft fails while learning stay armed so Nate can press again. */
    if (g_ir_learn != 0u && reason != IR_FAIL_CHECK) {
        g_ir_status = IR_STS_LEARN;
    } else {
        g_ir_status = IR_STS_BAD;
    }
}

/* Scale TIM2 ticks to ~100 µs units for Modbus dump (saturate at 255). */
static unsigned char ir_pulse_u100(unsigned int ticks)
{
    unsigned int v;

    v = ticks / IR_T_SCALE_100US;
    if (v > 255u) {
        v = 255u;
    }
    return (unsigned char)v;
}

/* Map Gree mode/fan nibbles → FCU CTRL_* (0xFF = invalid mode). */
static unsigned char ir_gree_mode_fc(unsigned char gmode)
{
    return (gmode <= 4u) ? gmode : 0xFFu;
}

static unsigned char ir_gree_fan_fc(unsigned char gfan)
{
    if (gfan == 1u) {
        return CTRL_FAN_LOW;
    }
    if (gfan == 2u) {
        return CTRL_FAN_MED;
    }
    if (gfan == 3u) {
        return CTRL_FAN_HIGH;
    }
    return CTRL_FAN_AUTO;
}

/* Open IR setpoint preview (cool/heat, unit on). Uses IR_SP_TO_MS hold. */
static void ir_sp_preview_open(void)
{
    if (g_set.on_off != 0u
        && (g_set.mode == CTRL_MODE_COOL || g_set.mode == CTRL_MODE_HEAT)) {
        g_sp_show = 1u;
        g_sp_from_ir = 1u;
        g_sp_idle_ms = 0u;
    }
}

/* Map unit fan enum → Gree fan field (0 auto, 1 low, 2 med, 3 high). */
static unsigned char ir_fan_to_gree(unsigned char fan)
{
    if (fan == CTRL_FAN_LOW) {
        return 1u;
    }
    if (fan == CTRL_FAN_MED) {
        return 2u;
    }
    if (fan == CTRL_FAN_HIGH) {
        return 3u;
    }
    return 0u; /* auto / ultra / custom */
}

/* Seed Gree prev so first IR temp press is a real delta. Prefer persisted
   remote °F (EEPROM) for the °C nibble; else active unit SP. */
static void ir_seed_baseline_from_unit(void)
{
    unsigned char sp_f;
    unsigned char nib;
    unsigned char i;
    unsigned char c;

    if (g_set.ir_remote_f >= g_set.sp_lo_f
        && g_set.ir_remote_f <= g_set.sp_hi_f) {
        sp_f = g_set.ir_remote_f;
    } else if (g_set.mode == CTRL_MODE_HEAT) {
        sp_f = g_set.heat_sp_f;
    } else {
        sp_f = g_set.cool_sp_f;
    }
    c = ir_f_to_c(sp_f);
    if (c <= 16u) {
        nib = 0u;
    } else if (c >= 31u) {
        nib = 15u;
    } else {
        nib = (unsigned char)(c - 16u);
    }

    g_ir_gree_prev[0] = (unsigned char)(
        (ir_fan_to_gree(g_set.fan) << 4)
        | ((g_set.on_off & 1u) << 3)
        | (g_set.mode & 7u));
    g_ir_gree_prev[1] = nib;
    for (i = 2u; i < 8u; i++) {
        g_ir_gree_prev[i] = 0u;
    }
    /* b3 const only — never seed UseF from units_f (fake C/F edge). */
    g_ir_gree_prev[3] = 0x50u;
    g_ir_gree_have_prev = 1u;
    g_ir_gree_rx_prev = 0u; /* seed is not a real RX */
    g_ir_temp_dir = 0u;
}

/* Infer remote UI whole °F from IR °C + press history.
   Known shadow (ir_remote_f != 0): every Up/Down is exactly ±1 °F — never
   multi-step catch-up and never bin_lo/bin_hi snap (those skipped 78/75).
   Unknown shadow: adopt bin_lo (Up) / bin_hi (Down) once to start history. */
static unsigned char ir_infer_remote_f(unsigned char prev_nib,
                                       unsigned char nib,
                                       unsigned char ch_temp)
{
    unsigned char c;
    unsigned char rf;
    unsigned char dir;

    c = (unsigned char)(nib + 16u);
    rf = g_set.ir_remote_f;
    dir = g_ir_temp_dir;

    if (ch_temp != 0u) {
        dir = (nib > prev_nib) ? 1u : 2u;
        g_ir_temp_dir = dir;
    } else if (dir == 0u) {
        /* Same IR °C, dir unknown: do not invent Up/Down from bin lo/hi
           (FW452 false-Down at seeded bin-hi). Wait for a nibble change. */
        return rf;
    }

    if (rf != 0u) {
        /* Known shadow: one press → one °F. */
        if (dir == 1u) {
            if (rf < 120u) {
                rf = (unsigned char)(rf + 1u);
            }
        } else if (rf > 32u) {
            rf = (unsigned char)(rf - 1u);
        }
        return rf;
    }

    /* Unknown shadow: seed from IR °C bin edge once. */
    if (dir == 1u) {
        return ir_c_bin_lo(c);
    }
    return ir_c_bin_hi(c);
}

/* True if power/mode/fan/temp match. Sleep/swing/timer/light/UseF/etc. ignored. */
static unsigned char ir_gree_actionable_equal(const unsigned char *a,
                                             const unsigned char *b)
{
    /* b0 bits 0–5: mode, power, fan. Sleep(7) + SwingV(6) excluded. */
    if ((a[0] & 0x3Fu) != (b[0] & 0x3Fu)) {
        return 0u;
    }
    /* b1 low nibble = temp (°C−16). */
    if ((a[1] & 0x0Fu) != (b[1] & 0x0Fu)) {
        return 0u;
    }
    return 1u;
}

/* Gree UseFahrenheit = b3 bit3 (1 = °F, 0 = °C). */
static unsigned char ir_gree_use_f(const unsigned char *st)
{
    return (unsigned char)((st[3] >> 3) & 1u);
}

/* Absolute remote °F from b4 when bit7 set: (b4 & 0x3F) + 60.
   Reject if IR °C nibble disagrees with trunc((°F − 32) × 5 / 9).
   Returns 0 when bit7 clear or check fails. b6/b7 ignored for SP. */
static unsigned char ir_gree_f_from_b4(const unsigned char *st)
{
    unsigned char b4;
    unsigned char rf;
    unsigned char c_frame;
    unsigned char c_expect;

    b4 = st[4];
    if ((b4 & 0x80u) == 0u) {
        return 0u;
    }
    rf = (unsigned char)((b4 & 0x3Fu) + 60u);
    c_frame = (unsigned char)(16u + (st[1] & 0x0Fu));
    c_expect = (unsigned char)(((unsigned int)(rf - 32u) * 5u) / 9u);
    if (c_frame != c_expect) {
        return 0u;
    }
    return rf;
}

/* Apply Gree state. Stateless (FW467): valid frame → SP from b4, units from bit6.
   ir_lockout ignores apply but still refreshes baseline. Panel never locked. */
static void ir_apply_gree(const unsigned char *st)
{
    unsigned char gmode;
    unsigned char gfan;
    unsigned char power;
    unsigned char key;
    unsigned char mode;
    unsigned char fan;
    unsigned char i;
    unsigned char prev_power;
    unsigned char prev_gmode;
    unsigned char prev_gfan;
    unsigned char prev_temp;
    unsigned char temp;
    unsigned char ch_power;
    unsigned char ch_mode;
    unsigned char ch_fan;
    unsigned char ch_temp;
    unsigned char use_f;
    unsigned char rf;
    unsigned char b4_bit6;
    unsigned char units_from_bit6;
    unsigned char prev_rf;
    unsigned int now;

    power = (unsigned char)((st[0] >> 3) & 1u);
    gmode = (unsigned char)(st[0] & 7u);
    gfan = (unsigned char)((st[0] >> 4) & 3u);
    temp = (unsigned char)(st[1] & 0x0Fu);
    mode = ir_gree_mode_fc(gmode);
    fan = ir_gree_fan_fc(gfan);
    use_f = ir_gree_use_f(st);
    rf = ir_gree_f_from_b4(st); /* 0 if bit7 clear or b1 reject */
    b4_bit6 = (unsigned char)((st[4] >> 6) & 1u);
    /* bit6 1 = °C → units_f 0; bit6 0 = °F → units_f 1 */
    units_from_bit6 = (b4_bit6 != 0u) ? 0u : 1u;
    prev_rf = g_set.ir_remote_f;

    g_ir_last_cmd = st[0];
    g_ir_last_addr = (unsigned int)st[0] | ((unsigned int)st[1] << 8);

    if (g_ir_learn != 0u) {
        g_ir_status = IR_STS_LEARN;
        g_ir_fail = IR_FAIL_NONE;
        for (i = 0u; i < 8u; i++) {
            g_ir_gree_prev[i] = st[i];
        }
        g_ir_gree_have_prev = 1u;
        g_ir_gree_rx_prev = 1u;
        g_ir_last_key = 0xFFu;
        return;
    }
    if (g_ui != UI_MAIN) {
        for (i = 0u; i < 8u; i++) {
            g_ir_gree_prev[i] = st[i];
        }
        g_ir_gree_have_prev = 1u;
        g_ir_gree_rx_prev = 1u;
        g_ir_last_key = 0xFFu;
        return;
    }

    if (g_ir_gree_have_prev == 0u) {
        ir_seed_baseline_from_unit();
    }

    /* Remote lockout: keep baseline fresh; do not change unit state. */
    if (g_set.ir_lockout != 0u) {
        g_ir_last_key = 0xFFu;
        for (i = 0u; i < 8u; i++) {
            g_ir_gree_prev[i] = st[i];
        }
        g_ir_gree_rx_prev = 1u;
        return;
    }

    if (use_f != 0u) {
        g_ir_saw_use_f = 1u;
    }

    prev_power = (unsigned char)((g_ir_gree_prev[0] >> 3) & 1u);
    prev_gmode = (unsigned char)(g_ir_gree_prev[0] & 7u);
    prev_gfan = (unsigned char)((g_ir_gree_prev[0] >> 4) & 3u);
    prev_temp = (unsigned char)(g_ir_gree_prev[1] & 0x0Fu);
    ch_power = (prev_power != power) ? 1u : 0u;
    ch_mode = (prev_gmode != gmode) ? 1u : 0u;
    ch_fan = (prev_gfan != gfan) ? 1u : 0u;
    ch_temp = (prev_temp != temp) ? 1u : 0u;

    key = 0xFFu;
    if (ch_power != 0u) {
        key = IR_MAP_POWER;
    } else if (ch_mode != 0u) {
        key = IR_MAP_MODE;
    } else if (ch_fan != 0u) {
        key = IR_MAP_FAN;
    } else if (rf != 0u && prev_rf != 0u && rf > prev_rf) {
        key = IR_MAP_UP;
    } else if (rf != 0u && prev_rf != 0u && rf < prev_rf) {
        key = IR_MAP_DOWN;
    } else if (ch_temp != 0u) {
        key = (temp > prev_temp) ? IR_MAP_UP : IR_MAP_DOWN;
    }
    g_ir_last_key = key;

    if (ch_power != 0u) {
        g_ir_temp_dir = 0u;
        sp_show_clear();
        if (g_set.on_off != power) {
            g_set.on_off = power;
            settings_mark_dirty();
            fan_apply_mode();
        }
    }
    if (ch_mode != 0u && mode != 0xFFu) {
        g_ir_temp_dir = 0u;
        sp_show_clear();
        if (g_set.mode != mode
            && !(mode == CTRL_MODE_DEHUM && dht_ok_for_dehum() == 0u)) {
            g_set.mode = mode;
            settings_mark_dirty();
        }
    }
    if (ch_fan != 0u) {
        g_ir_temp_dir = 0u;
        sp_show_clear();
        if (g_set.fan != fan) {
            g_set.fan = fan;
            settings_mark_dirty();
            fan_apply_mode();
        }
    }

    /* Stateless valid-frame apply: SP + units from b4. No edge/hold/infer. */
    if (rf != 0u && ch_power == 0u && ch_mode == 0u && ch_fan == 0u
        && g_set.on_off != 0u
        && (g_set.mode == CTRL_MODE_COOL || g_set.mode == CTRL_MODE_HEAT)) {
        now = g_ms;
        if (g_set.units_f != units_from_bit6) {
            g_set.units_f = units_from_bit6;
            settings_mark_dirty();
            g_ir_units_ms = now;
        }
        if (rf != g_set.ir_remote_f) {
            if (rf > g_set.ir_remote_f && g_set.ir_remote_f != 0u) {
                g_ir_temp_dir = 1u;
            } else if (rf < g_set.ir_remote_f && g_set.ir_remote_f != 0u) {
                g_ir_temp_dir = 2u;
            }
            g_set.ir_remote_f = rf;
            settings_mark_dirty();
            ir_sp_preview_open();
            set_active_setpoint_f(rf);
            g_ir_last_key = (g_ir_temp_dir == 1u) ? IR_MAP_UP
                          : (g_ir_temp_dir == 2u) ? IR_MAP_DOWN
                          : g_ir_last_key;
            g_ir_last_temp_ms = now;
        }
        /* unchanged SP = no-op */
    }

    refresh_patterns();
    for (i = 0u; i < 8u; i++) {
        g_ir_gree_prev[i] = st[i];
    }
    g_ir_gree_rx_prev = 1u;
}

/* Decode Gree-like HVAC: 32-bit block1 + 010 footer (+ optional block2). */
/* Kelvinator/Gree block checksum → high nibble of byte7 (ESPHome / IRremote). */
static unsigned char ir_gree_kelv_sum(const unsigned char *st)
{
    unsigned char sum;
    unsigned char pos;

    sum = 0x0Au;
    for (pos = 0u; pos < 4u; pos++) {
        sum = (unsigned char)(sum + (st[pos] & 0x0Fu));
    }
    for (pos = 4u; pos < 7u; pos++) {
        sum = (unsigned char)(sum + (st[pos] >> 4));
    }
    return (unsigned char)((sum & 0x0Fu) << 4);
}

/* Pack up to 4 LSB-first bytes from bitbuf[boff ..) into dst[0..nb). */
static void ir_gree_pack_bytes(const unsigned char *bitbuf,
                               unsigned char boff,
                               unsigned char avail,
                               unsigned char *dst,
                               unsigned char nb)
{
    unsigned char b;
    unsigned char bit;
    unsigned char byte;
    unsigned char n;

    for (b = 0u; b < nb; b++) {
        byte = 0u;
        n = (unsigned char)(b * 8u);
        for (bit = 0u; bit < 8u; bit++) {
            if ((unsigned char)(n + bit) < avail
                && bitbuf[(unsigned char)(boff + n + bit)] != 0u) {
                byte = (unsigned char)(byte | (unsigned char)(1u << bit));
            }
        }
        dst[b] = byte;
    }
}

static unsigned char ir_decode_gree(void)
{
    /* Static — keep large bitbufs off the STM8 stack (torn/wrong block2). */
    static unsigned char bitbuf[80];
    static unsigned char bitbuf2[40];
    unsigned char nbits;
    unsigned char ptry;
    unsigned char pstart;
    unsigned char idx;
    unsigned char found;
    unsigned char off;
    unsigned char b;
    unsigned char st[8];
    unsigned char best[8];
    unsigned char best_score;
    unsigned int lo;
    unsigned int hi;

    if (g_ir_npulses < 70u && g_ir_max_space_u100 < 150u) {
        return 0u; /* need a long capture or visible mid-gap */
    }
    if (g_ir_npulses < 40u) {
        return 0u;
    }

    found = 0u;
    best_score = 0u;
    for (b = 0u; b < 8u; b++) {
        best[b] = 0u;
    }
    for (ptry = 0u; ptry < 16u; ptry++) {
        pstart = (ptry < 8u) ? (unsigned char)(ptry * 2u)
               : (unsigned char)(1u + (unsigned char)(ptry - 8u) * 2u);
        if ((unsigned char)(pstart + 1u) >= g_ir_npulses) {
            continue;
        }
        nbits = 0u;
        idx = pstart;
        while (nbits < 80u && (unsigned char)(idx + 1u) < g_ir_npulses) {
            lo = g_ir_pulses[idx];
            idx++;
            if (lo < IR_T_BIT_LO_MIN || lo > IR_T_BIT_LO_MAX) {
                continue; /* single-half resync */
            }
            if (idx >= g_ir_npulses) {
                break;
            }
            hi = g_ir_pulses[idx];
            idx++;
            if (hi >= IR_T_GAP_GREE_MIN) {
                break; /* ~20 ms gap (YAP: often final, after both halves) */
            }
            if (hi > IR_T_BIT1_HI_MAX) {
                idx--;
                break;
            }
            bitbuf[nbits] = (hi >= IR_T_BIT_MID) ? 1u : 0u;
            nbits++;
        }
        if (nbits > g_ir_bits_got) {
            g_ir_bits_got = nbits;
        }
        if (nbits < 35u) {
            continue;
        }
        /* Hunt 010 connector; block1 byte3 high nibble 0x5 (UseF in low). */
        for (off = 0u; (unsigned char)(off + 35u) <= nbits; off++) {
            unsigned char rem;
            unsigned char score;
            unsigned char gi;
            unsigned char n2;

            if (bitbuf[(unsigned char)(off + 32u)] != 0u) {
                continue;
            }
            if (bitbuf[(unsigned char)(off + 33u)] != 1u) {
                continue;
            }
            if (bitbuf[(unsigned char)(off + 34u)] != 0u) {
                continue;
            }
            ir_gree_pack_bytes(bitbuf, off, 32u, st, 4u);
            /* High nibble 0x5 = Gree const; bits 2–3 = TempExtra / UseF. */
            if ((st[3] & 0xF0u) != 0x50u) {
                continue;
            }
            st[4] = 0u;
            st[5] = 0u;
            st[6] = 0u;
            st[7] = 0u;
            rem = (unsigned char)(nbits - (unsigned char)(off + 35u));
            /*
             * YAP: both halves continuous — 32 + 010 + block2, then final
             * ~20 ms gap. Pack rem (≥16) into st[4..7]. Only use classic
             * post-gap block2 when rem is thin (<16) — never replace a
             * solid continuous rem (that caused FW vs offline block2 skew).
             */
            if (rem >= 16u) {
                ir_gree_pack_bytes(bitbuf,
                                   (unsigned char)(off + 35u),
                                   rem, &st[4], 4u);
            } else {
                gi = 0u;
                while ((unsigned char)(gi + 1u) < g_ir_npulses) {
                    if (g_ir_pulses[gi] >= IR_T_GAP_GREE_MIN
                        || g_ir_pulses[(unsigned char)(gi + 1u)]
                               >= IR_T_GAP_GREE_MIN) {
                        break;
                    }
                    gi++;
                }
                while (gi < g_ir_npulses
                       && g_ir_pulses[gi] < IR_T_GAP_GREE_MIN) {
                    gi++;
                }
                if (gi < g_ir_npulses) {
                    gi++; /* past long space */
                }
                n2 = 0u;
                while (n2 < 40u && (unsigned char)(gi + 1u) < g_ir_npulses) {
                    lo = g_ir_pulses[gi];
                    gi++;
                    if (lo < IR_T_BIT_LO_MIN || lo > IR_T_BIT_LO_MAX) {
                        continue;
                    }
                    if (gi >= g_ir_npulses) {
                        break;
                    }
                    hi = g_ir_pulses[gi];
                    gi++;
                    if (hi > IR_T_BIT1_HI_MAX) {
                        break;
                    }
                    bitbuf2[n2] = (hi >= IR_T_BIT_MID) ? 1u : 0u;
                    n2++;
                }
                if (n2 >= 16u) {
                    ir_gree_pack_bytes(bitbuf2, 0u, n2, &st[4], 4u);
                    rem = n2;
                }
            }
            /* Score: head-aligned rem wins; Kelvinator only boosts off==0. */
            score = rem;
            if (off == 0u) {
                score = (unsigned char)(score + 50u);
                if (rem >= 28u
                    && (st[7] & 0xF0u) == ir_gree_kelv_sum(st)) {
                    score = (unsigned char)(score + 20u);
                }
            }
            if (found == 0u || score > best_score) {
                for (b = 0u; b < 8u; b++) {
                    best[b] = st[b];
                }
                best_score = score;
                found = 1u;
            }
        }
    }

    if (found == 0u) {
        return 0u;
    }

    for (b = 0u; b < 8u; b++) {
        g_ir_gree[b] = best[b];
        st[b] = best[b];
    }
    g_ir_gree_ok = 1u;
    /* Frame count bumps in ir_publish_capture (every real burst). */
    g_ir_status = IR_STS_OK;
    g_ir_fail = IR_FAIL_NONE;
    g_ir_have_last = 1u;
    ir_apply_gree(st);
    return 1u;
}

/* Decode NEC from g_ir_pulses[] (index 0 = leader low). Returns 1 on OK.
   FW420: late-join path when npulses ≥ 50 (bench Power: 55 pulses, SHORT). */
static unsigned char ir_decode_nec(void)
{
    unsigned int lo;
    unsigned int hi;
    unsigned long raw;
    unsigned char idx;
    unsigned char addr;
    unsigned char addr_inv;
    unsigned char cmd;
    unsigned char cmd_inv;
    unsigned char late;
    unsigned char bits_got;

    if (g_ir_npulses < 3u) {
        ir_fail(IR_FAIL_BITS);
        return 0u;
    }

    lo = g_ir_pulses[0];
    hi = g_ir_pulses[1];
    g_ir_dbg_a = lo;
    g_ir_dbg_b = hi;
    late = 0u;

    /* Truncated/odd leader → late-join. ≥34 half-periods ≈ cmd+inv tail.
       Clean frames keep late=0 so bit extract skips the leader pair. */
    if (g_ir_npulses >= 34u
        && (lo < IR_T_LEAD_LO_MIN
            || hi < IR_T_LEAD_HI_MIN
            || hi > IR_T_LEAD_HI_MAX)) {
        late = 1u;
    } else if (lo >= IR_T_LEAD_LO_MIN && hi <= IR_T_LEAD_RPT_MAX) {
        /* Repeat: long low + ~2.25 ms high (only if we already have a cmd). */
        if (g_ir_have_last != 0u) {
            g_ir_status = IR_STS_REPEAT;
            g_ir_fail = IR_FAIL_NONE;
            /* Frame count bumps in ir_publish_capture. */
            ir_apply_cmd(g_ir_last_cmd, 1u);
            return 1u;
        }
        ir_fail(IR_FAIL_SHORT);
        return 0u;
    } else if (lo < IR_T_LEAD_LO_MIN) {
        ir_fail(IR_FAIL_SHORT);
        return 0u;
    } else if (hi < IR_T_LEAD_HI_MIN || hi > IR_T_LEAD_HI_MAX) {
        ir_fail(IR_FAIL_LEAD_HI);
        return 0u;
    }

    if (late != 0u) {
        if (g_ir_npulses < 34u) {
            ir_fail(IR_FAIL_BITS);
            return 0u;
        }
    } else if (g_ir_npulses < 50u) {
        ir_fail(IR_FAIL_BITS);
        return 0u;
    }

    /* Collect bits (try several pulse starts when late), then hunt a
       mapped cmd⊕inv — deep late-join often only keeps the 16-bit tail. */
    addr = 0u;
    addr_inv = 0u;
    cmd = 0u;
    cmd_inv = 0u;
    {
        unsigned char bitbuf[40];
        unsigned char nbits;
        unsigned char w;
        unsigned char found;
        unsigned char pstart;
        unsigned char ptry;
        unsigned char best_nbits;

        found = 0u;
        best_nbits = 0u;
        bits_got = 0u;
        g_ir_bits_got = 0u;

        for (ptry = 0u; ptry < 28u; ptry++) {
            /* Late: pulse-tail first (cmd⊕inv), then even/odd head starts. */
            if (late != 0u) {
                if (ptry < 4u && g_ir_npulses >= 34u) {
                    /* Last 32 / 34 / 36 / 40 half-periods — Mode/Power
                       cmds historically sit in this undumped tail. */
                    {
                        unsigned char back;
                        back = (ptry == 0u) ? 32u
                             : (ptry == 1u) ? 34u
                             : (ptry == 2u) ? 36u : 40u;
                        if (g_ir_npulses < back) {
                            continue;
                        }
                        pstart = (unsigned char)(g_ir_npulses - back);
                    }
                } else if (ptry < 16u) {
                    pstart = (unsigned char)((ptry - 4u) * 2u);
                } else {
                    pstart = (unsigned char)(1u + (unsigned char)(ptry - 16u) * 2u);
                }
            } else {
                pstart = 2u;
            }
            if (late == 0u && ptry != 0u) {
                break; /* clean frame: only leader-skip start */
            }
            if ((unsigned char)(pstart + 1u) >= g_ir_npulses) {
                continue;
            }

            nbits = 0u;
            idx = pstart;
            while (nbits < 40u && (unsigned char)(idx + 1u) < g_ir_npulses) {
                lo = g_ir_pulses[idx];
                idx++;
                if (lo < IR_T_BIT_LO_MIN || lo > IR_T_BIT_LO_MAX) {
                    if (late != 0u) {
                        /* Phase slip: skip only this half-period so the
                           next edge can become the mark (FW439). */
                        continue;
                    }
                    break;
                }
                if (idx >= g_ir_npulses) {
                    break;
                }
                hi = g_ir_pulses[idx];
                idx++;
                /* Midpoint classify — no dead-zone break (FW431). */
                if (hi > IR_T_BIT1_HI_MAX) {
                    if (late != 0u) {
                        /* Long gap: do not consume as space — put back. */
                        idx--;
                        break;
                    }
                    break;
                }
                bitbuf[nbits] = (hi >= IR_T_BIT_MID) ? 1u : 0u;
                nbits++;
            }
            if (nbits > best_nbits) {
                best_nbits = nbits;
            }
            bits_got = best_nbits;
            g_ir_bits_got = best_nbits;

            if (nbits < 16u) {
                continue;
            }

            /* Prefer tail windows first — late-join keeps cmd⊕inv at end
               (Mode press: head bits 0xE8, Mode 24 in undumped tail). */
            w = (unsigned char)(nbits - 16u);
            for (;;) {
                unsigned char b;
                unsigned char a;
                unsigned char ai;
                unsigned char c;
                unsigned char ci;
                unsigned char take;
                unsigned char mapped;
                unsigned char ok;

                raw = 0ul;
                take = ((unsigned char)(nbits - w) >= 32u) ? 32u
                     : (unsigned char)(nbits - w);
                for (b = 0u; b < take; b++) {
                    if (bitbuf[(unsigned char)(w + b)] != 0u) {
                        raw |= (1ul << b);
                    }
                }
                a = (unsigned char)(raw & 0xFFul);
                ai = (unsigned char)((raw >> 8) & 0xFFul);
                c = (unsigned char)((raw >> 16) & 0xFFul);
                ci = (unsigned char)((raw >> 24) & 0xFFul);
                ok = 0u;

                if (take >= 32u
                    && (unsigned char)(a ^ ai) == 0xFFu
                    && (unsigned char)(c ^ ci) == 0xFFu) {
                    ok = 1u;
                } else if (take >= 24u
                           && (unsigned char)(c ^ ci) == 0xFFu) {
                    a = 0u;
                    ai = 0u;
                    ok = 1u;
                } else if (take >= 16u
                           && (unsigned char)((unsigned char)(raw & 0xFFul)
                              ^ (unsigned char)((raw >> 8) & 0xFFul))
                                  == 0xFFu) {
                    /* Tail-only: low 16 = cmd+inv (learn + runtime). */
                    c = (unsigned char)(raw & 0xFFul);
                    ci = (unsigned char)((raw >> 8) & 0xFFul);
                    a = 0u;
                    ai = 0u;
                    ok = 1u;
                }
                if (ok != 0u) {
                    mapped = 0u;
                    if ((g_set.ir_power != 0xFFu && c == g_set.ir_power)
                        || (g_set.ir_mode != 0xFFu && c == g_set.ir_mode)
                        || (g_set.ir_fan != 0xFFu && c == g_set.ir_fan)
                        || (g_set.ir_up != 0xFFu && c == g_set.ir_up)
                        || (g_set.ir_down != 0xFFu && c == g_set.ir_down)) {
                        mapped = 1u;
                    }

                    if (g_ir_learn != 0u) {
                        unsigned char slot;
                        unsigned char clash;

                        slot = g_ir_learn;
                        clash = 0u;
                        if (slot != 1u && g_set.ir_power != 0xFFu
                            && c == g_set.ir_power) {
                            clash = 1u;
                        }
                        if (slot != 2u && g_set.ir_mode != 0xFFu
                            && c == g_set.ir_mode) {
                            clash = 1u;
                        }
                        if (slot != 3u && g_set.ir_fan != 0xFFu
                            && c == g_set.ir_fan) {
                            clash = 1u;
                        }
                        if (slot != 4u && g_set.ir_up != 0xFFu
                            && c == g_set.ir_up) {
                            clash = 1u;
                        }
                        if (slot != 5u && g_set.ir_down != 0xFFu
                            && c == g_set.ir_down) {
                            clash = 1u;
                        }
                        if (clash == 0u) {
                            addr = a;
                            addr_inv = ai;
                            cmd = c;
                            cmd_inv = ci;
                            found = 1u;
                            break;
                        }
                    } else if (mapped != 0u) {
                        addr = a;
                        addr_inv = ai;
                        cmd = c;
                        cmd_inv = ci;
                        found = 1u;
                        break;
                    }
                }

                if (w == 0u) {
                    break;
                }
                w--;
            }
            if (found != 0u) {
                break;
            }
        }

        g_ir_last_addr = (unsigned int)addr | ((unsigned int)addr_inv << 8);
        g_ir_last_cmd = cmd;

        if (found != 0u) {
            /* Frame count bumps in ir_publish_capture. */
            g_ir_status = IR_STS_OK;
            g_ir_fail = IR_FAIL_NONE;
            g_ir_have_last = 1u;
            ir_apply_cmd(cmd, 0u);
            return 1u;
        }

        if (g_ir_learn != 0u) {
            ir_fail(IR_FAIL_CHECK);
            return 0u;
        }
        ir_fail(IR_FAIL_BITS);
        return 0u;
    }
}

/* Blocking capture once PE0 has fallen (mark started). Collect raw
   half-periods, then decode.
   FW437: quiet GAP_IDLE collect; if np<34 (mux glitch / AGC), hunt ~150 ms
   for the next falling edge and recapture (scope proves full NEC exists).
   FW460 raw_arm: mask UART RX IRQ (no Modbus stretch), no keep-tail.
   FW462: ~300 ms raw window; publish frozen dump snapshot; frame++ per burst.
   FW463 raw_arm: ~1 s window; no leader/short abandon; publish any np≥1. */
static void ir_capture(void)
{
    unsigned int t0;
    unsigned int dt;
    unsigned char lvl;
    unsigned char expect;
    unsigned char tries;
    unsigned char raw;
    unsigned char u_cr2;
    unsigned long acc;
    unsigned long raw_win;

    g_ir_busy = 1u;
    g_ir_pass_done = 1u;
    tries = 0u;
    raw = g_ir_raw_arm;
    u_cr2 = 0u;
    ir_budget_begin();
    /* Raw dump used to listen for about 1 s. The capture now yields by 350 ms. */
    raw_win = (raw != 0u) ? IR_T_CAP : IR_T_RAW_WIN;
    if (raw_win > IR_T_CAP) {
        raw_win = IR_T_CAP;
    }
    /* Steady blank while quiet-capturing — avoids slow one-digit mux crawl. */
    selects_off();
    if (raw != 0u) {
        /* Mask Modbus RX IRQ only — TIM4 is polled, not IRQ. */
        u_cr2 = UART2_CR2;
        UART2_CR2 = (unsigned char)(u_cr2 & (unsigned char)~UART2_CR2_RIEN);
    }

retry_capture:
    g_ir_npulses = 0u;
    g_ir_ovf = 0u;
    g_ir_fail = IR_FAIL_NONE;
    g_ir_gree_ok = 0u;
    g_ir_bits_got = 0u;
    acc = 0UL;
    /* Clear live buf — pub stays until this capture publishes (fresh dump). */
    {
        unsigned char zi;
        for (zi = 0u; zi < IR_PULSE_MAX; zi++) {
            g_ir_pulses[zi] = 0u;
        }
        for (zi = 0u; zi < 8u; zi++) {
            g_ir_gree[zi] = 0u;
        }
    }

    /* Pulse 0: remaining mark-low already in progress. */
    expect = 1u; /* waiting for high */
    t0 = tim2_cnt();
    for (;;) {
        unsigned int edge_to;
        unsigned long remain;

        if (raw != 0u) {
            /* FW463: open ~1 s from first edge; no leader / short gate.
               Idle does not end the window early — keep listening. */
            if (acc >= raw_win) {
                break;
            }
            remain = raw_win - acc;
            edge_to = IR_T_GAP_IDLE;
            if (remain < (unsigned long)edge_to) {
                edge_to = (unsigned int)remain;
            }
            if (edge_to == 0u) {
                break;
            }
            if (ir_wait_level(expect, edge_to) == 0u) {
                if (g_ir_budget_used >= IR_T_CAP) {
                    break;
                }
                acc += (unsigned long)edge_to;
                t0 = tim2_cnt();
                if (acc >= raw_win) {
                    break;
                }
                continue; /* still in the raw window — wait for next edge */
            }
            dt = (unsigned int)(tim2_cnt() - t0);
            if (g_ir_npulses < IR_PULSE_MAX) {
                g_ir_pulses[g_ir_npulses] = dt;
                g_ir_npulses++;
            } else if (g_ir_ovf < 255u) {
                g_ir_ovf++;
            }
            acc += (unsigned long)dt;
            t0 = tim2_cnt();
            expect = (expect != 0u) ? 0u : 1u;
            continue;
        }

        /* ---- normal (non-raw) path ---- */
        edge_to = IR_T_GAP_IDLE;
        if (expect == 0u
            && g_ir_npulses == 1u
            && g_ir_pulses[0] < IR_T_LEAD_LO_MIN) {
            /* Non-leader first mark: don't sit quiet for full GAP_IDLE. */
            edge_to = IR_T_SECOND_EDGE;
        }
        if (ir_wait_level(expect, edge_to) == 0u) {
            /* Idle timeout: end of burst (or never saw edge). */
            if (g_ir_npulses == 0u) {
                if (tries < IR_RETRY_MAX && ir_wait_fall_retry() != 0u) {
                    tries++;
                    goto retry_capture;
                }
                ir_fail(IR_FAIL_TIMEOUT);
                g_ir_busy = 0u;
                g_ir_prev_pe0 = ir_pe0();
                return;
            }
            /* Short first mark + no follow-up → glitch; drop quietly. */
            if (g_ir_npulses == 1u
                && g_ir_pulses[0] < IR_T_LEAD_LO_MIN) {
                if (g_ir_false_starts < 65535u) {
                    g_ir_false_starts++;
                }
                if (tries < IR_RETRY_MAX && ir_wait_fall_retry() != 0u) {
                    tries++;
                    goto retry_capture;
                }
                g_ir_status = IR_STS_IDLE;
                g_ir_fail = IR_FAIL_SHORT;
                g_ir_busy = 0u;
                g_ir_prev_pe0 = ir_pe0();
                return;
            }
            break;
        }
        dt = (unsigned int)(tim2_cnt() - t0);
        /* Keep-tail: when full, drop oldest IR_PULSE_SLIDE half-periods. */
        if (g_ir_npulses >= IR_PULSE_MAX) {
            unsigned char si;
            unsigned char keep;

            keep = (unsigned char)(IR_PULSE_MAX - IR_PULSE_SLIDE);
            for (si = 0u; si < keep; si++) {
                g_ir_pulses[si] = g_ir_pulses[(unsigned char)(si
                                 + IR_PULSE_SLIDE)];
            }
            g_ir_npulses = keep;
            if (g_ir_ovf < 255u) {
                g_ir_ovf++;
            }
        }
        g_ir_pulses[g_ir_npulses] = dt;
        g_ir_npulses++;
        t0 = tim2_cnt();
        expect = (expect != 0u) ? 0u : 1u;
    }

    /* Short stub = glitch before real frame — hunt and recapture (not raw). */
    if (raw == 0u
        && g_ir_npulses < IR_NPULSES_MIN
        && tries < IR_RETRY_MAX) {
        if (g_ir_false_starts < 65535u) {
            g_ir_false_starts++;
        }
        tries++;
        if (ir_wait_fall_retry() != 0u) {
            goto retry_capture;
        }
        /* No follow-up frame. */
        if (g_ir_npulses < 3u) {
            g_ir_status = IR_STS_IDLE;
            g_ir_fail = IR_FAIL_SHORT;
            g_ir_busy = 0u;
            g_ir_prev_pe0 = ir_pe0();
            return;
        }
    }

    /* Diag: longest half-period (Gree ~20 ms mid-gap) + dump near it. */
    {
        unsigned char pi;
        unsigned int best;
        unsigned char best_i;

        best = 0u;
        best_i = 0u;
        for (pi = 0u; pi < g_ir_npulses; pi++) {
            if (g_ir_pulses[pi] > best) {
                best = g_ir_pulses[pi];
                best_i = pi;
            }
        }
        g_ir_max_space_u100 = ir_pulse_u100(best);
        if (raw != 0u) {
            /* Full train from index 0 for paging via 28506. */
            g_ir_dump_base = 0u;
        } else if (g_ir_npulses > 48u) {
            unsigned char db;
            if (best_i > 16u) {
                db = (unsigned char)(best_i - 16u);
            } else {
                db = 0u;
            }
            if ((unsigned char)(db + 48u) > g_ir_npulses) {
                db = (unsigned char)(g_ir_npulses - 48u);
            }
            g_ir_dump_base = (unsigned char)(db & 0xFEu);
        } else {
            g_ir_dump_base = 0u;
        }
    }

    /* Gree HVAC first (long gap / full frame); NEC fallback. */
    if (ir_decode_gree() == 0u) {
        (void)ir_decode_nec();
    }

    /* Publish: raw any np≥1; else need ≥MIN real burst. */
    if (raw != 0u) {
        if (g_ir_npulses >= 1u) {
            ir_publish_capture();
        }
    } else if (g_ir_npulses >= IR_NPULSES_MIN) {
        ir_publish_capture();
    }

    /* Drain to idle high. */
    lvl = ir_pe0();
    if (lvl == 0u) {
        (void)ir_wait_level(1u, IR_T_GAP_IDLE);
    }
    if (raw != 0u) {
        UART2_CR2 = u_cr2;
    }
    g_ir_busy = 0u;
    g_ir_prev_pe0 = ir_pe0();
    /* Full 3-slot frame after blank capture. */
    refresh_display();
}

static void ir_learn_store(unsigned char cmd)
{
    unsigned char slot;
    unsigned char clash;

    slot = g_ir_learn;
    if (slot < 1u || slot > 5u) {
        return;
    }

    /* Do not bind the same NEC cmd to two keys (Fan/Up both got 0). */
    clash = 0u;
    if (slot != 1u && g_set.ir_power != 0xFFu && cmd == g_set.ir_power) {
        clash = 1u;
    } else if (slot != 2u && g_set.ir_mode != 0xFFu && cmd == g_set.ir_mode) {
        clash = 1u;
    } else if (slot != 3u && g_set.ir_fan != 0xFFu && cmd == g_set.ir_fan) {
        clash = 1u;
    } else if (slot != 4u && g_set.ir_up != 0xFFu && cmd == g_set.ir_up) {
        clash = 1u;
    } else if (slot != 5u && g_set.ir_down != 0xFFu && cmd == g_set.ir_down) {
        clash = 1u;
    }
    if (clash != 0u) {
        g_ir_last_cmd = cmd;
        g_ir_status = IR_STS_LEARN; /* stay armed for another press */
        g_ir_fail = IR_FAIL_CHECK;
        return;
    }

    if (slot == 1u) {
        g_set.ir_power = cmd;
    } else if (slot == 2u) {
        g_set.ir_mode = cmd;
    } else if (slot == 3u) {
        g_set.ir_fan = cmd;
    } else if (slot == 4u) {
        g_set.ir_up = cmd;
    } else {
        g_set.ir_down = cmd;
    }
    g_set.ir_map_ok = 1u;
    g_ir_learn = 0u;
    g_ir_status = IR_STS_OK;
    settings_mark_dirty();
}

static void ir_apply_cmd(unsigned char cmd, unsigned char is_repeat)
{
    unsigned char key;

    if (g_ir_learn != 0u) {
        /* Learn accepts first frame and NEC repeats (hold/repeat would
           otherwise skip Mode/Fan after Power was learned). */
        (void)is_repeat;
        ir_learn_store(cmd);
        return;
    }

    key = 0xFFu;
    if (cmd == g_set.ir_power && cmd != 0xFFu) {
        key = IR_MAP_POWER;
    } else if (cmd == g_set.ir_mode && cmd != 0xFFu) {
        key = IR_MAP_MODE;
    } else if (cmd == g_set.ir_fan && cmd != 0xFFu) {
        key = IR_MAP_FAN;
    } else if (cmd == g_set.ir_up && cmd != 0xFFu) {
        key = IR_MAP_UP;
    } else if (cmd == g_set.ir_down && cmd != 0xFFu) {
        key = IR_MAP_DOWN;
    }
    g_ir_last_key = key;
    if (key == 0xFFu) {
        return;
    }

    /* Repeats: only Up/Down keep stepping; Power/Mode/Fan are one-shot. */
    if (is_repeat != 0u
        && key != IR_MAP_UP && key != IR_MAP_DOWN) {
        return;
    }

    /* Menu screens: ignore remote (panel owns settings). */
    if (g_ui != UI_MAIN) {
        return;
    }

    if (key == IR_MAP_POWER) {
        /* Toggle only — never assign NEC cmd (188) into on_off. */
        sp_show_clear();
        if (g_set.on_off != 0u) {
            g_set.on_off = 0u;
        } else {
            g_set.on_off = 1u;
        }
        settings_mark_dirty();
        fan_apply_mode();
        refresh_patterns();
        return;
    }
    if (key == IR_MAP_MODE) {
        sp_show_clear();
        mode_cycle_next();
        refresh_patterns();
        return;
    }
    if (key == IR_MAP_FAN) {
        sp_show_clear();
        if (g_set.on_off == 0u) {
            g_set.on_off = 1u;
            settings_mark_dirty();
        }
        fan_button_cycle();
        return;
    }
    if (key == IR_MAP_UP || key == IR_MAP_DOWN) {
        if (g_set.on_off == 0u) {
            return;
        }
        if (g_set.mode != CTRL_MODE_COOL && g_set.mode != CTRL_MODE_HEAT) {
            return;
        }
        if (g_sp_show == 0u) {
            ir_sp_preview_open();
            refresh_patterns();
            return;
        }
        if (key == IR_MAP_UP) {
            bump_active_setpoint(1);
        } else {
            bump_active_setpoint(-1);
        }
        g_sp_from_ir = 1u;
        g_sp_idle_ms = 0u;
        refresh_patterns();
    }
}

static void ir_poll(void)
{
    unsigned char lvl;

    if (g_ir_busy != 0u || g_ir_pass_done != 0u) {
        return;
    }
    lvl = ir_pe0();
    /* Falling edge (idle high → mark low) starts a capture — learn-era. */
    if (g_ir_prev_pe0 != 0u && lvl == 0u) {
        ir_capture();
        return;
    }
    g_ir_prev_pe0 = lvl;
}

/* ---- buttons / menu ---- */

static void buttons_init(void)
{
    BIT_CLR(PE_DDR, 1u << 5);
    BIT_SET(PE_CR1, 1u << 5);
    BIT_CLR(PE_CR2, 1u << 5);

    BIT_CLR(PC_DDR, (1u << 1) | (1u << 2) | (1u << 3) | (1u << 5));
    BIT_SET(PC_CR1, (1u << 1) | (1u << 2) | (1u << 3) | (1u << 5));
    BIT_CLR(PC_CR2, (1u << 1) | (1u << 2) | (1u << 3) | (1u << 5));
}

static unsigned char btn_fan(void)
{
    return ((PC_IDR & (1u << 1)) == 0u) ? 1u : 0u;
}

static unsigned char btn_up(void)
{
    return ((PC_IDR & (1u << 2)) == 0u) ? 1u : 0u;
}

static unsigned char btn_down(void)
{
    return ((PC_IDR & (1u << 3)) == 0u) ? 1u : 0u;
}

static unsigned char btn_m(void)
{
    return ((PC_IDR & (1u << 5)) == 0u) ? 1u : 0u;
}

static unsigned char btn_power(void)
{
    return ((PE_IDR & (1u << 5)) == 0u) ? 1u : 0u;
}

/* Update one button's debounced level. Returns the stable (debounced) value.
   Edge detection in buttons_task uses this, not the raw pin. */
static unsigned char btn_debounce(unsigned char raw, unsigned char *stable,
                                  unsigned char *seen, unsigned int *hold_ms,
                                  unsigned int dt)
{
    if (raw != *seen) {
        *seen = raw;
        *hold_ms = 0u;
        return *stable;
    }
    if (*hold_ms < BTN_DEBOUNCE_MS) {
        *hold_ms = (unsigned int)(*hold_ms + dt);
        if (*hold_ms >= BTN_DEBOUNCE_MS) {
            *stable = raw;
        }
    }
    return *stable;
}

/* Ultra-low → low → medium → high → auto → … */
static void fan_button_cycle(void)
{
    unsigned char next;

    switch (g_set.fan) {
    case 1u: next = 2u; break;
    case 2u: next = 3u; break;
    case 3u: next = 4u; break;
    case 4u: next = 6u; break;
    default: next = 1u; break; /* auto/custom/unknown → ultra-low */
    }
    g_set.fan = next;
    settings_mark_dirty();
    fan_apply_mode();
    refresh_patterns();
}

static unsigned char menu_index_of(unsigned char p)
{
    unsigned char i;

    for (i = 0u; i < MENU_PARAM_COUNT; i++) {
        if (MENU_PARAMS[i] == p) {
            return i;
        }
    }
    return 0u;
}

static void menu_enter(void)
{
    g_set_menu = g_set;
    g_ui = UI_MENU_PARAM;
    g_menu_param = MENU_PARAMS[0];
    g_menu_idle_ms = 0u;
    refresh_patterns();
}

static void menu_exit_save(void)
{
    g_mb_addr = g_set.mb_addr;
    settings_save();
    ir_seed_baseline_from_unit();
    g_ui = UI_MAIN;
    refresh_patterns();
}

static void menu_exit_nosave(void)
{
    /* Put the pre-menu settings back now. The EEPROM read finishes in later slices. */
    g_set = g_set_menu;
    g_set_dirty = 0u;
    settings_load();
    g_ui = UI_MAIN;
    refresh_patterns();
}

static void bump_menu_value(int dir)
{
    int v;

    v = (int)g_menu_value + dir;
    if (v < 0) {
        v = 0;
    }
    if (v > 99) {
        v = 99;
    }
    g_menu_value = (unsigned char)v;
}

static void sp_show_clear(void)
{
    g_sp_show = 0u;
    g_sp_from_ir = 0u;
    g_sp_idle_ms = 0u;
}

/* Remote UI °F → IR whole °C: round((F−32)×5/9). */
static unsigned char ir_f_to_c(unsigned char f)
{
    int num;
    int c;

    num = ((int)f - 32) * 5;
    if (num >= 0) {
        c = (num + 4) / 9; /* round half up */
    } else {
        c = (num - 4) / 9;
    }
    if (c < 0) {
        c = 0;
    }
    if (c > 50) {
        c = 50;
    }
    return (unsigned char)c;
}

/* Lowest whole °F whose round-to-°C equals c (search comfort band). */
static unsigned char ir_c_bin_lo(unsigned char c)
{
    unsigned char f;

    for (f = 40u; f <= 95u; f++) {
        if (ir_f_to_c(f) == c) {
            return f;
        }
    }
    /* Fallback: C×9/5+32 */
    f = (unsigned char)((c * 9u) / 5u + 32u);
    return f;
}

/* Highest whole °F in the same IR °C bin. */
static unsigned char ir_c_bin_hi(unsigned char c)
{
    unsigned char f;
    unsigned char last;

    last = ir_c_bin_lo(c);
    for (f = last; f <= 95u; f++) {
        if (ir_f_to_c(f) == c) {
            last = f;
        } else if (f > last) {
            break;
        }
    }
    return last;
}

/* Cool edits 28310; Heat edits 28311. Absolute °F, clamped to sp_lo/sp_hi. */
static void set_active_setpoint_f(unsigned char f)
{
    unsigned char *sp;
    unsigned char v;

    if (g_set.mode == CTRL_MODE_HEAT) {
        sp = &g_set.heat_sp_f;
    } else {
        sp = &g_set.cool_sp_f;
    }
    v = f;
    if (v < g_set.sp_lo_f) {
        v = g_set.sp_lo_f;
    }
    if (v > g_set.sp_hi_f) {
        v = g_set.sp_hi_f;
    }
    if (v != *sp) {
        *sp = v;
        settings_mark_dirty();
    }
}

/* Cool edits 28310; Heat edits 28311. Clamped to sp_lo/sp_hi. */
static void bump_active_setpoint(int dir)
{
    unsigned char *sp;
    int v;

    if (g_set.mode == CTRL_MODE_HEAT) {
        sp = &g_set.heat_sp_f;
    } else {
        sp = &g_set.cool_sp_f;
    }
    v = (int)(*sp) + dir;
    if (v < (int)g_set.sp_lo_f) {
        v = (int)g_set.sp_lo_f;
    }
    if (v > (int)g_set.sp_hi_f) {
        v = (int)g_set.sp_hi_f;
    }
    if ((unsigned char)v != *sp) {
        *sp = (unsigned char)v;
        settings_mark_dirty();
    }
}

static void buttons_task(void)
{
    static unsigned char prev_up;
    static unsigned char prev_dn;
    static unsigned char prev_m;
    static unsigned char prev_pw;
    static unsigned char prev_fan;
    static unsigned char st_up;
    static unsigned char st_dn;
    static unsigned char st_m;
    static unsigned char st_pw;
    static unsigned char st_fan;
    static unsigned char seen_up;
    static unsigned char seen_dn;
    static unsigned char seen_m;
    static unsigned char seen_pw;
    static unsigned char seen_fan;
    static unsigned int hold_up;
    static unsigned int hold_dn;
    static unsigned int hold_m;
    static unsigned int hold_pw;
    static unsigned int hold_fan;
    static unsigned int last_ms;
    unsigned char up;
    unsigned char dn;
    unsigned char m;
    unsigned char pw;
    unsigned char fan;
    unsigned char idx;
    unsigned int now;
    unsigned int dt;

    tick_service();
    now = g_ms;
    dt = (unsigned int)(now - last_ms);
    last_ms = now;
    /* Clamp after long ADC/EEPROM so one catch-up doesn't skip UI. */
    if (dt > 50u) {
        dt = 50u;
    }

    /* Debounce raw pins before edge detect (spec 3×10 ms). */
    up = btn_debounce(btn_up(), &st_up, &seen_up, &hold_up, dt);
    dn = btn_debounce(btn_down(), &st_dn, &seen_dn, &hold_dn, dt);
    m = btn_debounce(btn_m(), &st_m, &seen_m, &hold_m, dt);
    pw = btn_debounce(btn_power(), &st_pw, &seen_pw, &hold_pw, dt);
    fan = btn_debounce(btn_fan(), &st_fan, &seen_fan, &hold_fan, dt);

    /* Wall ms from TIM4 — not "6 ms per frame" (shift overhead made
       hold-M ~16 s and idle ~30 s). */
    if (g_ui != UI_MAIN) {
        g_menu_idle_ms = (unsigned int)(g_menu_idle_ms + dt);
        if (g_menu_idle_ms >= MENU_TO_MS) {
            menu_exit_nosave();
            fan_apply_mode();
            prev_up = up;
            prev_dn = dn;
            prev_m = m;
            prev_pw = pw;
            prev_fan = fan;
            return;
        }
    }

    /* Hold M 10 s from main → menu; short press cycles mode. */
    if (g_ui == UI_MAIN) {
        if (g_sp_show != 0u
            && g_set.mode != CTRL_MODE_COOL
            && g_set.mode != CTRL_MODE_HEAT) {
            sp_show_clear();
            refresh_patterns();
        }
        if (g_sp_show != 0u) {
            unsigned int sp_limit;

            g_sp_idle_ms = (unsigned int)(g_sp_idle_ms + dt);
            sp_limit = (g_sp_from_ir != 0u) ? IR_SP_TO_MS : SP_TO_MS;
            if (g_sp_idle_ms >= sp_limit) {
                sp_show_clear();
                refresh_patterns();
            }
        }

        if (m != 0u) {
            g_m_hold_ms = (unsigned int)(g_m_hold_ms + dt);
            if (g_m_hold_ms >= BTN_HOLD_MS) {
                g_m_hold_ms = 0u;
                sp_show_clear();
                menu_enter();
            }
        } else {
            if (prev_m != 0u && g_m_hold_ms > 0u && g_m_hold_ms < BTN_HOLD_MS) {
                sp_show_clear();
                mode_cycle_next();
                refresh_patterns();
            }
            g_m_hold_ms = 0u;
        }

        /* Power toggles on/off; Fan steps fixed speeds. */
        if (pw != 0u && prev_pw == 0u) {
            sp_show_clear();
            if (g_set.on_off != 0u) {
                g_set.on_off = 0u;
            } else {
                g_set.on_off = 1u;
            }
            settings_mark_dirty();
            fan_apply_mode();
            refresh_patterns();
        }
        if (fan != 0u && prev_fan == 0u) {
            sp_show_clear();
            if (g_set.on_off == 0u) {
                g_set.on_off = 1u;
                settings_mark_dirty();
            }
            fan_button_cycle();
        }

        /* Up/Down: Cool → 28310, Heat → 28311. First press shows SP;
           further presses bump ±1 °F within sp_lo/sp_hi. Invalid in
           auto / fan / dehum (CXI manual) and while unit is off. */
        if (g_set.on_off != 0u
            && (g_set.mode == CTRL_MODE_COOL || g_set.mode == CTRL_MODE_HEAT)
            && ((up != 0u && prev_up == 0u) || (dn != 0u && prev_dn == 0u))) {
            if (g_sp_show == 0u) {
                g_sp_show = 1u;
                g_sp_from_ir = 0u; /* panel preview → 8 s */
                g_sp_idle_ms = 0u;
                refresh_patterns();
            } else {
                if (up != 0u && prev_up == 0u) {
                    bump_active_setpoint(1);
                }
                if (dn != 0u && prev_dn == 0u) {
                    bump_active_setpoint(-1);
                }
                g_sp_from_ir = 0u;
                g_sp_idle_ms = 0u;
                refresh_patterns();
            }
        }
    } else {
        sp_show_clear();
    }

    if (g_ui == UI_MENU_PARAM) {
        /* Only button edges reset idle — do not clear every tick (that
           broke the 20 s timeout). */
        if (up != 0u && prev_up == 0u) {
            g_menu_idle_ms = 0u;
            idx = menu_index_of(g_menu_param);
            if (idx + 1u < MENU_PARAM_COUNT) {
                g_menu_param = MENU_PARAMS[idx + 1u];
            }
            refresh_patterns();
        }
        if (dn != 0u && prev_dn == 0u) {
            g_menu_idle_ms = 0u;
            idx = menu_index_of(g_menu_param);
            if (idx > 0u) {
                g_menu_param = MENU_PARAMS[idx - 1u];
            }
            refresh_patterns();
        }
        if (m != 0u && prev_m == 0u) {
            g_menu_idle_ms = 0u;
            g_menu_value = menu_value_for_param(g_menu_param);
            g_ui = UI_MENU_VALUE;
            refresh_patterns();
        }
        if (pw != 0u && prev_pw == 0u) {
            menu_exit_save();
            fan_apply_mode();
        }
    } else if (g_ui == UI_MENU_VALUE) {
        if (up != 0u && prev_up == 0u) {
            g_menu_idle_ms = 0u;
            bump_menu_value(1);
            refresh_patterns();
        }
        if (dn != 0u && prev_dn == 0u) {
            g_menu_idle_ms = 0u;
            bump_menu_value(-1);
            refresh_patterns();
        }
        if (m != 0u && prev_m == 0u) {
            g_menu_idle_ms = 0u;
            menu_apply_value(g_menu_param, g_menu_value);
            g_ui = UI_MENU_PARAM;
            refresh_patterns();
        }
        if (pw != 0u && prev_pw == 0u) {
            menu_exit_nosave();
            fan_apply_mode();
        }
    }

    prev_up = up;
    prev_dn = dn;
    prev_m = m;
    prev_pw = pw;
    prev_fan = fan;
}

void main(void)
{
    unsigned int since_sample;

    /* Startup cleared RAM. Capture the reset cause before clearing the flags. */
    g_reset_sr = RST_SR;
    RST_SR = 0x1Fu;
    iwdg_refresh();

    outputs_safe();
    clock_init();
    iwdg_refresh();
    timer_init_1ms();
    uart2_init();
    adc_init();
    buttons_init();
    ir_init();
    __asm__("rim");

    selects_off();
    shift_msb_first(0x00u);
    selects_off();

    g_fault_room = FAULT_ROOM;
    g_fault_coil = FAULT_COIL;
    g_room_tf = 0;
    g_coil_tf = 0;
    g_pat_d2 = FONT_DASH;
    g_pat_d1 = FONT_DASH;
    g_pat_led = LED123_BLUE;
    g_pat_led_dim = 0u;
    g_mux_led_dim_phase = 0u;
    g_rx_len = 0u;
    g_gap_ms = 0u;
    g_txing = 0u;
    g_frame_len = 0u;
    g_frame_ready = 0u;
    g_mux_slot = 0u;
    g_mux_last_ms = 0u;
    g_ms = 0u;
    g_busy_mux = 0u;
    g_set_dirty = 0u;
    g_fan_tune_dirty = 0u;
    g_gap_dirty = 0u;
    g_climate_dirty = 0u;
    g_set_reload = 0u;
    g_ir_pass_done = 0u;
    g_minutes = 0u;
    g_ms_accum = 0u;
    g_mb_ok = 0u;
    g_mb_crc_err = 0u;
    g_ee_writes = 0u;
    g_ee_err = EE_ERR_NONE;
    g_ee_load = 1u;
    g_pending_addr = 0u;
    g_addr_pending = 0u;
    g_ui = UI_MAIN;
    g_menu_param = 1u;
    g_menu_value = 0u;
    g_menu_idle_ms = 0u;
    g_m_hold_ms = 0u;
    g_sp_show = 0u;
    g_sp_from_ir = 0u;
    g_sp_idle_ms = 0u;

    settings_load();
    ee_boot_wait();
    fan_init();
    valve_init();
    gap_load();
    ee_boot_wait();
    /* Hold front-panel Power at power-up to keep SWIM for stm8flash/debug. */
    g_swd_skip = btn_power();
    g_dht_pin = DHT_PIN_PD1;
    climate_load();
    ee_boot_wait();
    ee_start_read(EE_OP_WD_LOAD, WD_EE_ADDR, WD_EE_LEN);
    ee_boot_wait();
    dht22_init();
    sample_sensors();
    since_sample = 0u;
    iwdg_refresh();

    for (;;) {
        g_ir_pass_done = 0u;
        /* Refresh patterns every frame so mode/fan Auto LED timing tracks g_ms. */
        refresh_patterns();

        /* PB7 / pin 14: scope tick when quiet; soft-UART idle when 28504=2. */
        if (g_verbosity < DBG_UART_VERB) {
            BIT_SET(PB_ODR, 1u << 7);
        }
        refresh_display();
        if (g_verbosity < DBG_UART_VERB) {
            BIT_CLR(PB_ODR, 1u << 7);
        }

        /* Reply between mux frames; mux_poll keeps slots alive during DE/TX. */
        mb_service();

        /* One pass is about 4 ms after the FW479 mux (was ~10 ms, counted as 6). */
        g_ms_accum = (unsigned int)(g_ms_accum + 4u);
        since_sample = (unsigned int)(since_sample + 4u);
        buttons_task();
        ir_poll();
        tach_poll();
        fan_loop();
        dht_swd_service();
        dht22_poll();
        control_tick();

        if (since_sample >= SAMPLE_EVERY_MS) {
            since_sample = 0u;
            sample_sensors();
        }

        if (g_ms_accum >= 60000u) {
            g_ms_accum = 0u;
            if (g_minutes < 65535u) {
                g_minutes++;
            }
        }

        /* One refresh per main-loop pass. Not from an interrupt. */
        iwdg_refresh();
    }
}
