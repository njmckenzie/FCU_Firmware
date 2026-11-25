/* Spare-board 0–99 count display test (FF-15).

   Counts 0→99→0, ~1 s per value, on the two 7-segment digits.
     Even: LED9 heat on; digit 1 DP on; digit 2 DP off
     Odd:  LED7 cool on; digit 2 DP on; digit 1 DP off

   Drive = proven static-0xFF path (no TIM4):
     blank → PE1 OD settle shift → one select LOW and HOLD
   Continuous mux: digit1 → LED group → digit2.

   Glyphs use SEG_* “on” bits from the post-M segment map.
   SEGMENT_ACTIVE_LOW inverts the byte before shift (same sense
   as the finder after one M).

   Bench (spare only): Korad 12 V EC6; ST-LINK SWIM/GND/RST;
   PROG1 +5 disconnected. Flash only with Nate OK.
*/

#include "stm8s105.h"
#include "display_map.h"

#define SLOT_DIGIT_1   0
#define SLOT_LED_GROUP 1
#define SLOT_DIGIT_2   2

#define SHIFT_PHASE_MS 5u

#define BIT_SET(reg, mask) \
    ((reg) = (unsigned char)((reg) | (unsigned char)(mask)))
#define BIT_CLR(reg, mask) \
    ((reg) = (unsigned char)((reg) & (unsigned char)~(unsigned char)(mask)))

static unsigned char g_pat_d1;
static unsigned char g_pat_d2;
static unsigned char g_pat_led;
static unsigned char g_count; /* 0..99 */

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

/* ---- timing ---- */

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

/* ---- Proven '164 drive ---- */

static void pe1_write(unsigned char one)
{
    if (one != 0u) {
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

/* MSB first: bit7 → Q7, bit0 → Q0. */
static void shift_msb_first(unsigned char pattern)
{
    unsigned char mask;

#if SEGMENT_ACTIVE_LOW
    pattern = (unsigned char)~pattern;
#endif

    BIT_CLR(PD_ODR, 1u << 0);
    for (mask = 0x80u; mask != 0u; mask = (unsigned char)(mask >> 1)) {
        pe1_write((pattern & mask) != 0u ? 1u : 0u);
        clock_pulse();
    }
    pe1_write(1u);
}

static void selects_off(void)
{
    BIT_SET(PG_CR1, 1u << 0);
    BIT_SET(PG_CR2, 1u << 0);
    BIT_SET(PG_DDR, 1u << 0);
    BIT_SET(PG_ODR, 1u << 0);

    BIT_SET(PC_CR1, (1u << 6) | (1u << 7));
    BIT_SET(PC_CR2, (1u << 6) | (1u << 7));
    BIT_SET(PC_DDR, (1u << 6) | (1u << 7));
    BIT_SET(PC_ODR, (1u << 6) | (1u << 7));
}

static void select_slot(unsigned char slot)
{
    BIT_SET(PG_CR1, 1u << 0);
    BIT_SET(PG_CR2, 1u << 0);
    BIT_SET(PG_DDR, 1u << 0);

    BIT_SET(PC_CR1, (1u << 6) | (1u << 7));
    BIT_SET(PC_CR2, (1u << 6) | (1u << 7));
    BIT_SET(PC_DDR, (1u << 6) | (1u << 7));

    if (slot == SLOT_DIGIT_1) {
        BIT_CLR(PG_ODR, 1u << 0);
        BIT_SET(PC_ODR, (1u << 6) | (1u << 7));
    } else if (slot == SLOT_LED_GROUP) {
        BIT_SET(PG_ODR, 1u << 0);
        BIT_CLR(PC_ODR, 1u << 6);
        BIT_SET(PC_ODR, 1u << 7);
    } else {
        BIT_SET(PG_ODR, 1u << 0);
        BIT_SET(PC_ODR, 1u << 6);
        BIT_CLR(PC_ODR, 1u << 7);
    }
}

static void refresh_slot(unsigned char pattern, unsigned char slot)
{
    selects_off();
    shift_msb_first(pattern);
    BIT_CLR(PD_ODR, 1u << 0);
    pe1_write(1u);
    select_slot(slot);
    wait_ms(SLOT_HOLD_MS);
    select_slot(slot);
}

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
    BIT_SET(PD_ODR, 1u << 2);
    BIT_SET(PD_CR1, (1u << 0) | (1u << 2) | (1u << 3) | (1u << 4) | (1u << 7));
    BIT_SET(PD_CR2, 1u << 0);
    BIT_SET(PD_DDR, (1u << 0) | (1u << 2) | (1u << 3) | (1u << 4) | (1u << 7));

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

static void apply_count(unsigned char n)
{
    unsigned char tens;
    unsigned char ones;
    unsigned char even;

    tens = (unsigned char)(n / 10u);
    ones = (unsigned char)(n % 10u);
    even = ((n & 1u) == 0u) ? 1u : 0u;

    g_pat_d1 = DIGIT_FONT[tens];
    g_pat_d2 = DIGIT_FONT[ones];

    if (even != 0u) {
        /* Even: heat LED9; DP on digit 1 only. */
        g_pat_d1 = (unsigned char)(g_pat_d1 | SEG_DP);
        g_pat_led = LED9_RED_HEAT;
    } else {
        /* Odd: cool LED7; DP on digit 2 only. */
        g_pat_d2 = (unsigned char)(g_pat_d2 | SEG_DP);
        g_pat_led = LED7_BLUE;
    }
}

void main(void)
{
    unsigned int elapsed_ms;
    /* Approx visible hold time for one full 3-slot refresh.
       Shift overhead is extra wall time; count timer uses hold only
       so the period stays near COUNT_PERIOD_MS of lit time. */
    unsigned int frame_ms;

    outputs_safe();
    clock_hsi_16mhz();

    selects_off();
    shift_msb_first(0x00u);
    selects_off();

    g_count = 0u;
    apply_count(g_count);
    elapsed_ms = 0u;
    frame_ms = (unsigned int)(SLOT_HOLD_MS * 3u);

    for (;;) {
        BIT_SET(PB_ODR, 1u << 7);
        refresh_display();
        BIT_CLR(PB_ODR, 1u << 7);

        elapsed_ms = (unsigned int)(elapsed_ms + frame_ms);
        if (elapsed_ms >= COUNT_PERIOD_MS) {
            elapsed_ms = 0u;
            g_count++;
            if (g_count > 99u) {
                g_count = 0u;
            }
            apply_count(g_count);
        }
    }
}
