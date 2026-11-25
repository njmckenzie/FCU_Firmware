/* Spare-board build step 2 — room + coil thermistor on the display.

   ADC1 averages ≥16 samples on PB2 (AIN2 / room) and PB3 (AIN3 / coil).
   Converts via the manual thermistor chart (therm_table.h) to tenths °F.
   Shows rounded whole °F on the two digits (measured Light Test map).
   Alternates room ↔ coil every few seconds; Fan button forces a switch.
   LED1 = room view, LED9 = coil view. Faults: P4 room, P5 coil.

   Display drive = proven static-0xFF path (Nate video: full 8.8. both
   digits lit). Continuous refresh of glyphs the same way:
     1. selects_off (all HIGH)
     2. shift_msb_first with PE1 true open-drain + settle per phase
     3. assert ONE select LOW and HOLD (digit1 / LED / digit2)
   Do NOT use the TIM4 / fast mux that went all-dark.

   Digit-2 Q7 lights segment c, not dp — never OR SEG_DP into d2.

   Bench (spare board only):
     Korad 12 V on EC6+; ST-LINK SWIM/GND/RST only (+5 V DISCONNECTED).
     stm8flash write + verify + -R. No unlock.
*/

#include "stm8s105.h"
#include "display_map.h"
#include "therm_table.h"

/* ---- Easy #defines for unmeasured / tweakable hardware ---- */

/* Pull-ups on the ADC dividers (AGENT_CONTEXT). Must match the
   tables in therm_table.h — regenerate if you change these. */
#define ROOM_PULLUP_KOHM_X10  THERM_ROOM_PULLUP_KOHM_X10  /* 51 = 5.1 kΩ */
#define COIL_PULLUP_KOHM_X10  THERM_COIL_PULLUP_KOHM_X10  /* 47 = 4.7 kΩ */

/* ADC channels (STM8S105: PB2=AIN2, PB3=AIN3). */
#define ADC_CH_ROOM  2u
#define ADC_CH_COIL  3u

/* Average this many single conversions per sensor. */
#define ADC_AVG_SAMPLES  16u

/* How long each sensor stays on the digits before swapping. */
#define VIEW_HOLD_MS  3000u

/* Proven solid-0xFF settle (same as static all-on / solid-8 hold). */
#define SHIFT_PHASE_MS  5u

/* Hold one select low after each shift (continuous refresh slot). */
#define SLOT_HOLD_MS  80u

/* Fault display: ADC outside the chart range (open / short). */
#define FAULT_NONE  0
#define FAULT_ROOM  4  /* P4 */
#define FAULT_COIL  5  /* P5 */

#define VIEW_ROOM  0
#define VIEW_COIL  1

#define SLOT_DIGIT_1   0
#define SLOT_LED_GROUP 1
#define SLOT_DIGIT_2   2

#define BIT_SET(reg, mask) \
    ((reg) = (unsigned char)((reg) | (unsigned char)(mask)))
#define BIT_CLR(reg, mask) \
    ((reg) = (unsigned char)((reg) & (unsigned char)~(unsigned char)(mask)))

/* Compile-time check: pull-up #defines match generated tables. */
typedef char pullup_room_ok[(ROOM_PULLUP_KOHM_X10 == THERM_ROOM_PULLUP_KOHM_X10) ? 1 : -1];
typedef char pullup_coil_ok[(COIL_PULLUP_KOHM_X10 == THERM_COIL_PULLUP_KOHM_X10) ? 1 : -1];

/* Segment bitmasks: bit N = QN. Measured map: a=Q0 … g=Q6, dp=Q7. */
#define SEG_A  (1u << SEG_A_Q)
#define SEG_B  (1u << SEG_B_Q)
#define SEG_C  (1u << SEG_C_Q)
#define SEG_D  (1u << SEG_D_Q)
#define SEG_E  (1u << SEG_E_Q)
#define SEG_F  (1u << SEG_F_Q)
#define SEG_G  (1u << SEG_G_Q)
#define SEG_DP (1u << SEG_DP_Q)

static const unsigned char DIGIT_FONT[10] = {
    /* 0 */ (unsigned char)(SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F),
    /* 1 */ (unsigned char)(SEG_B | SEG_C),
    /* 2 */ (unsigned char)(SEG_A | SEG_B | SEG_D | SEG_E | SEG_G),
    /* 3 */ (unsigned char)(SEG_A | SEG_B | SEG_C | SEG_D | SEG_G),
    /* 4 */ (unsigned char)(SEG_B | SEG_C | SEG_F | SEG_G),
    /* 5 */ (unsigned char)(SEG_A | SEG_C | SEG_D | SEG_F | SEG_G),
    /* 6 */ (unsigned char)(SEG_A | SEG_C | SEG_D | SEG_E | SEG_F | SEG_G),
    /* 7 */ (unsigned char)(SEG_A | SEG_B | SEG_C),
    /* 8 */ (unsigned char)(SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F | SEG_G),
    /* 9 */ (unsigned char)(SEG_A | SEG_B | SEG_C | SEG_D | SEG_F | SEG_G)
};

/* P = a b e f g; blank; dash = g */
#define FONT_P     (unsigned char)(SEG_A | SEG_B | SEG_E | SEG_F | SEG_G)
#define FONT_BLANK 0u
#define FONT_DASH  (unsigned char)(SEG_G)

/* Live display patterns (updated after each ADC pass). */
static unsigned char g_pat_d1;
static unsigned char g_pat_d2;
static unsigned char g_pat_led;

static unsigned char g_view;       /* VIEW_ROOM or VIEW_COIL */
static unsigned int  g_view_ms;    /* ms left in this view */
static unsigned char g_fault_room;
static unsigned char g_fault_coil;
static int           g_room_tf;    /* tenths °F */
static int           g_coil_tf;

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
        BIT_CLR(PG_ODR, 1u << 0); /* CN8 pin 4 / PG0 */
        BIT_SET(PC_ODR, (1u << 6) | (1u << 7));
    } else if (slot == SLOT_LED_GROUP) {
        BIT_SET(PG_ODR, 1u << 0);
        BIT_CLR(PC_ODR, 1u << 6); /* CN8 pin 6 / PC6 */
        BIT_SET(PC_ODR, 1u << 7);
    } else {
        BIT_SET(PG_ODR, 1u << 0);
        BIT_SET(PC_ODR, 1u << 6);
        BIT_CLR(PC_ODR, 1u << 7); /* CN8 pin 5 / PC7 */
    }
}

/* One slot the way 0xFF stays solid: blank → shift → hold select. */
static void refresh_slot(unsigned char pattern, unsigned char slot)
{
    selects_off();
    shift_msb_first(pattern);
    BIT_CLR(PD_ODR, 1u << 0);
    pe1_write(1u);
    select_slot(slot);
    wait_ms(SLOT_HOLD_MS);
    /* Re-assert mid-hold (same habit as solid-8) in case anything floated. */
    select_slot(slot);
}

/* Full glyph refresh: digit1 → LED marker → digit2. */
static void refresh_display(void)
{
    refresh_slot(g_pat_d1, SLOT_DIGIT_1);
    refresh_slot(g_pat_led, SLOT_LED_GROUP);
    refresh_slot(g_pat_d2, SLOT_DIGIT_2);
    selects_off();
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
    /* Keep TIM4 off — do not revive the dark mux path. */
    TIM4_CR1 = 0x00;

    BIT_CLR(PA_ODR, (1u << 4) | (1u << 6));
    BIT_SET(PA_CR1, (1u << 4) | (1u << 6));
    BIT_SET(PA_DDR, (1u << 4) | (1u << 6));

    /* PB1 ULN, PB4 valve, PB7 debug: driven low. PB2/PB3 stay analog. */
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

    BIT_SET(PE_ODR, 1u << 1);
    BIT_CLR(PE_CR1, 1u << 1); /* true open-drain */
    BIT_CLR(PE_CR2, 1u << 1);
    BIT_SET(PE_DDR, 1u << 1);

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

/* Fan button (PC1) raw: 0 = pressed. */
static unsigned char fan_pressed(void)
{
    return (PC_IDR & (1u << 1)) == 0u ? 1u : 0u;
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

/* Early heartbeat so a SWIM-halted chip is obvious (no blink). */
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
    CLK_PCKENR2 = (unsigned char)(CLK_PCKENR2 | CLK_PCKENR2_ADC);
}

/* ---- ADC ---- */

static void adc_pins_analog(void)
{
    /* PB2 / PB3: floating input (DDR=0, CR1=0, CR2=0). */
    BIT_CLR(PB_DDR, (1u << 2) | (1u << 3));
    BIT_CLR(PB_CR1, (1u << 2) | (1u << 3));
    BIT_CLR(PB_CR2, (1u << 2) | (1u << 3));
}

static void adc_init(void)
{
    adc_pins_analog();
    ADC_CR1 = 0x00;                 /* single, fADC = fMASTER/2 default */
    ADC_CR2 = ADC_CR2_ALIGN;        /* right-aligned */
    ADC_CR3 = 0x00;
    ADC_TDRL = (unsigned char)((1u << 2) | (1u << 3)); /* Schmitt off AIN2/3 */
    ADC_TDRH = 0x00;
    ADC_CR1 = ADC_CR1_ADON;         /* wake the ADC */
    spin_n(50u);                    /* tSTAB */
}

static unsigned int adc_read_once(unsigned char channel)
{
    unsigned int v;
    unsigned int guard;

    ADC_CSR = (unsigned char)(channel & 0x0Fu);
    /* Second ADON starts conversion while ADON already set. */
    ADC_CR1 = (unsigned char)(ADC_CR1 | ADC_CR1_ADON);

    guard = 20000u;
    while ((ADC_CSR & ADC_CSR_EOC) == 0u) {
        if (guard == 0u) {
            return 0u;
        }
        guard--;
    }

    v = (unsigned int)ADC_DRH;
    v = (unsigned int)((v << 8) | (unsigned int)ADC_DRL);
    /* Reading DRH/DRL clears EOC on this part. */
    return v & 0x03FFu;
}

static unsigned int adc_average(unsigned char channel)
{
    unsigned int sum;
    unsigned char i;

    sum = 0u;
    for (i = 0u; i < ADC_AVG_SAMPLES; i++) {
        sum = (unsigned int)(sum + adc_read_once(channel));
    }
    return (unsigned int)(sum / ADC_AVG_SAMPLES);
}

/* ---- thermistor lookup (linear interpolate between chart points) ---- */

/* Returns 1 and writes tenths °F, or 0 if outside the table (fault). */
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
            /* adc falls as temperature rises. */
            num = (long)(a0 - adc) * (long)(t1 - t0);
            den = (long)(a0 - a1);
            *out_tf = (int)(t0 + (int)((num + den / 2L) / den));
            return 1u;
        }
    }
    return 0u;
}

/* ---- display composition ---- */

static unsigned char digit_pattern(unsigned char d)
{
    if (d > 9u) {
        return FONT_BLANK;
    }
    return DIGIT_FONT[d];
}

/* Build g_pat_* from the active view. Rounded whole °F, 0–99. */
static void refresh_patterns(void)
{
    int tf;
    unsigned char fault;
    unsigned char whole;
    unsigned char d1;
    unsigned char d2;

    if (g_view == VIEW_ROOM) {
        tf = g_room_tf;
        fault = g_fault_room;
        /* LED1 blue alone-Q; co-lit LED4 is OK for a view marker. */
        g_pat_led = (unsigned char)(1u << LED1_BLUE_Q);
    } else {
        tf = g_coil_tf;
        fault = g_fault_coil;
        g_pat_led = (unsigned char)(1u << LED9_RED_HEAT_Q);
    }

    if (fault != 0u) {
        g_pat_d1 = FONT_P;
        g_pat_d2 = digit_pattern(fault);
        return;
    }

    if (tf < 0) {
        /* Below 0 °F: show dashes (2-digit limit). */
        g_pat_d1 = FONT_DASH;
        g_pat_d2 = FONT_DASH;
        return;
    }

    /* Round half-up: 724 tenths → 72 °F, 725 → 73 °F. */
    {
        int rounded;

        rounded = (tf + 5) / 10;
        if (rounded > 99) {
            g_pat_d1 = FONT_DASH;
            g_pat_d2 = FONT_DASH;
            return;
        }
        whole = (unsigned char)rounded;
    }

    d1 = (unsigned char)(whole / 10u);
    d2 = (unsigned char)(whole % 10u);
    /* Digit-2 Q7 is segment c (not dp) — never OR SEG_DP into d2. */
    g_pat_d1 = (d1 == 0u) ? FONT_BLANK : digit_pattern(d1);
    g_pat_d2 = digit_pattern(d2);
}

static void set_view(unsigned char view)
{
    g_view = view;
    g_view_ms = VIEW_HOLD_MS;
    refresh_patterns();
}

static void sample_sensors(void)
{
    unsigned int adc;
    int tf;

    adc = adc_average(ADC_CH_ROOM);
    if (therm_lookup(THERM_ROOM, adc, &tf)) {
        g_room_tf = tf;
        g_fault_room = 0u;
    } else {
        g_fault_room = FAULT_ROOM;
        g_room_tf = 0;
    }

    adc = adc_average(ADC_CH_COIL);
    if (therm_lookup(THERM_COIL, adc, &tf)) {
        g_coil_tf = tf;
        g_fault_coil = 0u;
    } else {
        g_fault_coil = FAULT_COIL;
        g_coil_tf = 0;
    }

    refresh_patterns();
}

void main(void)
{
    unsigned char fan_prev;
    unsigned char fan_now;
    /* Approx visible time per full refresh (3 slots). Shift overhead
       is extra; view timer uses hold time only, same idea as before. */
    unsigned int frame_ms;
    unsigned int since_sample;

    (void)sizeof(pullup_room_ok);
    (void)sizeof(pullup_coil_ok);

    outputs_safe();
    clock_hsi_16mhz();
    buttons_init();
    adc_init();

    selects_off();
    shift_msb_first(0x00u);
    selects_off();

    g_view = VIEW_ROOM;
    g_view_ms = VIEW_HOLD_MS;
    g_fault_room = FAULT_ROOM;
    g_fault_coil = FAULT_COIL;
    g_room_tf = 0;
    g_coil_tf = 0;
    g_pat_d1 = FONT_DASH;
    g_pat_d2 = FONT_DASH;
    g_pat_led = (unsigned char)(1u << LED1_BLUE_Q);

    sample_sensors();
    fan_prev = fan_pressed();
    since_sample = 0u;
    frame_ms = (unsigned int)(SLOT_HOLD_MS * 3u);

    for (;;) {
        /* Heartbeat while refreshing (MCU alive; not SWIM-halted). */
        BIT_SET(PB_ODR, 1u << 7);
        refresh_display();
        BIT_CLR(PB_ODR, 1u << 7);

        if (g_view_ms > frame_ms) {
            g_view_ms = (unsigned int)(g_view_ms - frame_ms);
        } else {
            set_view(g_view == VIEW_ROOM ? VIEW_COIL : VIEW_ROOM);
        }

        fan_now = fan_pressed();
        if (fan_now != 0u && fan_prev == 0u) {
            set_view(g_view == VIEW_ROOM ? VIEW_COIL : VIEW_ROOM);
        }
        fan_prev = fan_now;

        /* Resample about every ~500 ms of visible hold time. */
        since_sample = (unsigned int)(since_sample + frame_ms);
        if (since_sample >= 500u) {
            since_sample = 0u;
            sample_sensors();
        }
    }
}
