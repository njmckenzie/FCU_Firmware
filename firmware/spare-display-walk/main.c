/* Spare-board segment finder — button-stepped Q/slot walk.

   24 steps (wrap at ends):
     0–7:   Digit 1 (RIGHT/PG0), Q0–Q7
     8–15:  LED group, Q0–Q7
     16–23: Digit 2 (LEFT/PC7), Q0–Q7

   Buttons (active low):
     Up (PC2)   = next step
     Down (PC3) = previous step
     M (PC5)    = toggle segment polarity (active-high ↔ active-low)

   Beeps (PE6; assume high = on):
     Short × (Q+1) on each step (and after polarity toggle)
     One long beep when the mux slot changes (digit1 ↔ LEDs ↔ digit2)

   Drive = proven static-0xFF path (not TIM4 mux):
     blank → PE1 OD settle shift → assert ONE select LOW and HOLD
   After each step change the '164 is loaded once; the select stays
   low and is re-asserted every SLOT_HOLD_MS (2 ms) so the lamp is
   solid (not a 1 s blink) at OEM slot cadence. TIM4 stays off.

   Bench (spare board only):
     Korad 12 V on EC6; ST-LINK SWIM/GND/RST only (+5 V DISCONNECTED).
     stm8flash write + verify + -R. No unlock. No flash without Nate OK.
*/

#include "stm8s105.h"
#include "display_map.h"

#define SLOT_DIGIT_1   0
#define SLOT_LED_GROUP 1
#define SLOT_DIGIT_2   2

#define STEP_COUNT     24u
#define Q_COUNT        8u

#define POL_ACTIVE_HIGH 0u
#define POL_ACTIVE_LOW  1u

/* Proven solid-0xFF settle (same as sensor-display / solid-8). */
#define SHIFT_PHASE_MS  5u

/* SLOT_HOLD_MS comes from display_map.h (OEM 2 ms re-assert). */

/* Button debounce: stable pressed samples before an edge fires. */
#define DEBOUNCE_MS     20u

#define BEEP_SHORT_ON_MS   40u
#define BEEP_SHORT_OFF_MS  40u
#define BEEP_LONG_ON_MS   200u
#define BEEP_LONG_OFF_MS   80u

#define BIT_SET(reg, mask) \
    ((reg) = (unsigned char)((reg) | (unsigned char)(mask)))
#define BIT_CLR(reg, mask) \
    ((reg) = (unsigned char)((reg) & (unsigned char)~(unsigned char)(mask)))

#define MAP_Q_OK(v) ((v) == SEG_UNKNOWN || (v) <= 7)

typedef char map_q_check[(
    MAP_Q_OK(SEG_A_Q) && MAP_Q_OK(SEG_B_Q) && MAP_Q_OK(SEG_C_Q) &&
    MAP_Q_OK(SEG_D_Q) && MAP_Q_OK(SEG_E_Q) && MAP_Q_OK(SEG_F_Q) &&
    MAP_Q_OK(SEG_G_Q) && MAP_Q_OK(SEG_DP_Q) &&
    MAP_Q_OK(LED1_BLUE_Q) && MAP_Q_OK(LED2_BLUE_Q) &&
    MAP_Q_OK(LED3_BLUE_Q) && MAP_Q_OK(LED4_WHITE_Q) &&
    MAP_Q_OK(LED5_WHITE_Q) && MAP_Q_OK(LED6_WHITE_Q) &&
    MAP_Q_OK(LED7_BLUE_Q) && MAP_Q_OK(LED9_RED_HEAT_Q)
) ? 1 : -1];

static unsigned char g_step;      /* 0..23 */
static unsigned char g_polarity;  /* POL_ACTIVE_HIGH or POL_ACTIVE_LOW */
static unsigned char g_slot;      /* derived from g_step */
static unsigned char g_q;         /* derived from g_step */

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

/* ~1 ms at HSI 16 MHz (same calibration as display-walk / solid-8). */
static void wait_ms(unsigned int ms)
{
    while (ms != 0u) {
        volatile unsigned int spins;

        spins = 2000u;
        while (spins != 0u) {
            spins--;
        }
        ms--;
    }
}

/* ---- Proven '164 drive (blank → PE1 settle shift → hold select) ---- */

static void pe1_write(unsigned char one)
{
    if (one != 0u) {
        /* Release true open-drain; board pull-up = logic 1. */
        BIT_SET(PE_ODR, 1u << 1);
    } else {
        BIT_CLR(PE_ODR, 1u << 1);
    }
}

static void clock_pulse(void)
{
    wait_ms(SHIFT_PHASE_MS);
    BIT_SET(PD_ODR, 1u << 0);
    wait_ms(SHIFT_PHASE_MS);
    BIT_CLR(PD_ODR, 1u << 0);
    wait_ms(SHIFT_PHASE_MS);
}

/* MSB first: bit7 → Q7, bit0 → Q0 (same as Light Test / static 0xFF). */
static void shift_msb_first(unsigned char pattern)
{
    unsigned char mask;

    BIT_CLR(PD_ODR, 1u << 0);
    for (mask = 0x80u; mask != 0u; mask = (unsigned char)(mask >> 1)) {
        pe1_write((pattern & mask) != 0u ? 1u : 0u);
        clock_pulse();
    }
    pe1_write(1u);
}

/* All selects HIGH (inactive). Re-assert push-pull drive. */
static void selects_off(void)
{
    BIT_SET(PG_CR1, 1u << 0);
    BIT_SET(PG_CR2, 1u << 0);
    BIT_SET(PG_DDR, 1u << 0);
    BIT_SET(PG_ODR, 1u << 0); /* digit 1 off */

    BIT_SET(PC_CR1, (1u << 6) | (1u << 7));
    BIT_SET(PC_CR2, (1u << 6) | (1u << 7));
    BIT_SET(PC_DDR, (1u << 6) | (1u << 7));
    BIT_SET(PC_ODR, (1u << 6) | (1u << 7)); /* LED + digit 2 off */
}

/* Assert exactly one select LOW (active). Re-assert DDR/CR1/CR2. */
static void select_slot(unsigned char slot)
{
    BIT_SET(PG_CR1, 1u << 0);
    BIT_SET(PG_CR2, 1u << 0);
    BIT_SET(PG_DDR, 1u << 0);

    BIT_SET(PC_CR1, (1u << 6) | (1u << 7));
    BIT_SET(PC_CR2, (1u << 6) | (1u << 7));
    BIT_SET(PC_DDR, (1u << 6) | (1u << 7));

    if (slot == SLOT_DIGIT_1) {
        BIT_CLR(PG_ODR, 1u << 0); /* CN8 pin 4 / PG0 — Digit 1 RIGHT */
        BIT_SET(PC_ODR, (1u << 6) | (1u << 7));
    } else if (slot == SLOT_LED_GROUP) {
        BIT_SET(PG_ODR, 1u << 0);
        BIT_CLR(PC_ODR, 1u << 6); /* CN8 pin 6 / PC6 */
        BIT_SET(PC_ODR, 1u << 7);
    } else {
        BIT_SET(PG_ODR, 1u << 0);
        BIT_SET(PC_ODR, 1u << 6);
        BIT_CLR(PC_ODR, 1u << 7); /* CN8 pin 5 / PC7 — Digit 2 LEFT */
    }
}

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
    /* Keep TIM4 off — do not revive the dark mux / UG bug path. */
    TIM4_CR1 = 0x00;

    BIT_CLR(PA_ODR, (1u << 4) | (1u << 6));
    BIT_SET(PA_CR1, (1u << 4) | (1u << 6));
    BIT_SET(PA_DDR, (1u << 4) | (1u << 6));

    BIT_CLR(PB_ODR, (1u << 1) | (1u << 4) | (1u << 7));
    BIT_SET(PB_CR1, (1u << 1) | (1u << 4) | (1u << 7));
    BIT_SET(PB_CR2, 1u << 7);
    BIT_SET(PB_DDR, (1u << 1) | (1u << 4) | (1u << 7));

    BIT_SET(PC_ODR, (1u << 6) | (1u << 7));
    BIT_SET(PC_CR1, (1u << 6) | (1u << 7));
    BIT_SET(PC_CR2, (1u << 6) | (1u << 7));
    BIT_SET(PC_DDR, (1u << 6) | (1u << 7));

    BIT_CLR(PD_ODR, (1u << 0) | (1u << 3) | (1u << 4) | (1u << 7));
    BIT_SET(PD_ODR, 1u << 2); /* fan PWM idle high = off (active low) */
    BIT_SET(PD_CR1, (1u << 0) | (1u << 2) | (1u << 3) | (1u << 4) | (1u << 7));
    BIT_SET(PD_CR2, 1u << 0);
    BIT_SET(PD_DDR, (1u << 0) | (1u << 2) | (1u << 3) | (1u << 4) | (1u << 7));

    /* PE1 = '164 data (true OD). PE6 = buzzer (PP, idle low). */
    BIT_SET(PE_ODR, 1u << 1);
    BIT_CLR(PE_ODR, 1u << 6);
    BIT_CLR(PE_CR1, 1u << 1);
    BIT_SET(PE_CR1, 1u << 6);
    BIT_CLR(PE_CR2, 1u << 1);
    BIT_CLR(PE_CR2, 1u << 6);
    BIT_SET(PE_DDR, (1u << 1) | (1u << 6));

    BIT_SET(PG_ODR, 1u << 0);
    BIT_CLR(PG_ODR, 1u << 1);
    BIT_SET(PG_CR1, (1u << 0) | (1u << 1));
    BIT_SET(PG_CR2, 1u << 0);
    BIT_SET(PG_DDR, (1u << 0) | (1u << 1));
}

/* Buttons: active low, inputs with pull-up (CR1=1, DDR=0). */
static void buttons_init(void)
{
    /* PE5 SW5 Power, PC1 SW4 Fan, PC2 SW1 Up, PC3 SW2 Down, PC5 SW3 M */
    BIT_CLR(PE_DDR, 1u << 5);
    BIT_SET(PE_CR1, 1u << 5);
    BIT_CLR(PE_CR2, 1u << 5);

    BIT_CLR(PC_DDR, (1u << 1) | (1u << 2) | (1u << 3) | (1u << 5));
    BIT_SET(PC_CR1, (1u << 1) | (1u << 2) | (1u << 3) | (1u << 5));
    BIT_CLR(PC_CR2, (1u << 1) | (1u << 2) | (1u << 3) | (1u << 5));
}

static unsigned char btn_up_raw(void)
{
    return (PC_IDR & (1u << 2)) == 0u ? 1u : 0u;
}

static unsigned char btn_down_raw(void)
{
    return (PC_IDR & (1u << 3)) == 0u ? 1u : 0u;
}

static unsigned char btn_m_raw(void)
{
    return (PC_IDR & (1u << 5)) == 0u ? 1u : 0u;
}

/* ---- buzzer (PE6). Polarity not confirmed; high = on assumed. ---- */

static void buzzer_on(void)
{
    BIT_SET(PE_ODR, 1u << 6);
}

static void buzzer_off(void)
{
    BIT_CLR(PE_ODR, 1u << 6);
}

/* Keep the current select asserted while beeping so the lamp stays lit. */
static void hold_select_ms(unsigned int ms)
{
    while (ms != 0u) {
        select_slot(g_slot);
        wait_ms(1u);
        ms--;
    }
}

static void beep_short(void)
{
    buzzer_on();
    hold_select_ms(BEEP_SHORT_ON_MS);
    buzzer_off();
    hold_select_ms(BEEP_SHORT_OFF_MS);
}

static void beep_long(void)
{
    buzzer_on();
    hold_select_ms(BEEP_LONG_ON_MS);
    buzzer_off();
    hold_select_ms(BEEP_LONG_OFF_MS);
}

static void beep_q_count(unsigned char q)
{
    unsigned char n;

    for (n = 0u; n <= q; n++) {
        beep_short();
    }
}

/* ---- step / pattern ---- */

static void decode_step(unsigned char step, unsigned char *slot, unsigned char *q)
{
    if (step < Q_COUNT) {
        *slot = SLOT_DIGIT_1;
        *q = step;
    } else if (step < (unsigned char)(Q_COUNT * 2u)) {
        *slot = SLOT_LED_GROUP;
        *q = (unsigned char)(step - Q_COUNT);
    } else {
        *slot = SLOT_DIGIT_2;
        *q = (unsigned char)(step - (unsigned char)(Q_COUNT * 2u));
    }
}

static unsigned char pattern_for_q(unsigned char q, unsigned char polarity)
{
    unsigned char bit;

    bit = (unsigned char)(1u << q);
    if (polarity == POL_ACTIVE_LOW) {
        return (unsigned char)~bit;
    }
    return bit;
}

/* Blank → shift one bit (or inverted) → hold the step's select. */
static void apply_drive(void)
{
    unsigned char pat;

    decode_step(g_step, &g_slot, &g_q);
    pat = pattern_for_q(g_q, g_polarity);

    selects_off();
    shift_msb_first(pat);
    BIT_CLR(PD_ODR, 1u << 0);
    pe1_write(1u);
    select_slot(g_slot);
}

static void announce_step(unsigned char prev_slot, unsigned char slot_changed)
{
    (void)prev_slot;
    if (slot_changed != 0u) {
        beep_long();
    }
    beep_q_count(g_q);
}

static void goto_step(unsigned char new_step, unsigned char force_slot_beep)
{
    unsigned char prev_slot;
    unsigned char new_slot;
    unsigned char new_q;
    unsigned char slot_changed;

    prev_slot = g_slot;
    decode_step(new_step, &new_slot, &new_q);
    slot_changed = (force_slot_beep != 0u || new_slot != prev_slot) ? 1u : 0u;

    g_step = new_step;
    apply_drive();
    announce_step(prev_slot, slot_changed);
}

static void step_next(void)
{
    unsigned char n;

    n = (unsigned char)(g_step + 1u);
    if (n >= STEP_COUNT) {
        n = 0u; /* wrap */
    }
    goto_step(n, 0u);
}

static void step_prev(void)
{
    unsigned char n;

    if (g_step == 0u) {
        n = (unsigned char)(STEP_COUNT - 1u); /* wrap */
    } else {
        n = (unsigned char)(g_step - 1u);
    }
    goto_step(n, 0u);
}

static void polarity_toggle(void)
{
    g_polarity = (g_polarity == POL_ACTIVE_HIGH) ? POL_ACTIVE_LOW : POL_ACTIVE_HIGH;
    apply_drive();
    /* Acknowledge with the same Q-count beeps (no long slot beep). */
    beep_q_count(g_q);
}

/* ---- startup ---- */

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

unsigned char __sdcc_external_startup(void)
{
    pb7_earliest_blink();
    outputs_safe();
    return 0;
}

static void clock_hsi_16mhz(void)
{
    CLK_ECKR = (unsigned char)(CLK_ECKR & (unsigned char)~CLK_ECKR_HSEEN);
    CLK_SWCR = 0x00;
    CLK_SWR = CLK_SOURCE_HSI;
    CLK_ICKR = (unsigned char)(CLK_ICKR | CLK_ICKR_HSIEN);
    CLK_CKDIVR = 0x00;
    CLK_PCKENR1 = 0xFF;
}

void main(void)
{
    unsigned char up_prev;
    unsigned char down_prev;
    unsigned char m_prev;
    unsigned char up_now;
    unsigned char down_now;
    unsigned char m_now;
    unsigned char up_stable;
    unsigned char down_stable;
    unsigned char m_stable;
    unsigned char deb_ms;

    (void)sizeof(map_q_check);

    outputs_safe();
    clock_hsi_16mhz();
    buttons_init();
    buzzer_off();

    selects_off();
    shift_msb_first(0x00u);
    selects_off();

    /* Working polarity on this spare = active-low (Nate: one M, then map). */
#if SEGMENT_ACTIVE_LOW
    g_polarity = POL_ACTIVE_LOW;
#else
    g_polarity = POL_ACTIVE_HIGH;
#endif
    g_step = 0u;
    g_slot = SLOT_DIGIT_1;
    g_q = 0u;

    /* First lamp: Digit 1 / Q0. Force a long beep so slot start is clear. */
    goto_step(0u, 1u);

    up_prev = 0u;
    down_prev = 0u;
    m_prev = 0u;
    up_stable = 0u;
    down_stable = 0u;
    m_stable = 0u;
    deb_ms = 0u;

    for (;;) {
        /* Heartbeat: MCU alive (not SWIM-halted). */
        BIT_SET(PB_ODR, 1u << 7);
        select_slot(g_slot);
        wait_ms(SLOT_HOLD_MS);
        BIT_CLR(PB_ODR, 1u << 7);

        /* Debounce over DEBOUNCE_MS of 2 ms samples. */
        up_now = btn_up_raw();
        down_now = btn_down_raw();
        m_now = btn_m_raw();

        if (up_now == up_stable && down_now == down_stable && m_now == m_stable) {
            if (deb_ms < DEBOUNCE_MS) {
                deb_ms = (unsigned char)(deb_ms + SLOT_HOLD_MS);
            }
        } else {
            up_stable = up_now;
            down_stable = down_now;
            m_stable = m_now;
            deb_ms = 0u;
        }

        if (deb_ms >= DEBOUNCE_MS) {
            if (up_stable != 0u && up_prev == 0u) {
                step_next();
            } else if (down_stable != 0u && down_prev == 0u) {
                step_prev();
            } else if (m_stable != 0u && m_prev == 0u) {
                polarity_toggle();
            }
            up_prev = up_stable;
            down_prev = down_stable;
            m_prev = m_stable;
        }

        spin_n(1u); /* keep optimizer from stripping loop body */
    }
}
