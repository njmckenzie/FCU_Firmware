/* Spare-board 0–99 count display test (FF-15).

   Counts 0→99→0 on the two digits, 1.0 s wall time per value.
     Even: LED9 heat; digit-1 select DP on; digit-2 DP off
     Odd:  LED7 cool; digit-2 select DP on; digit-1 DP off

   Physical left/right: PG0 “digit 1” is the RIGHT lamp, PC7
   “digit 2” is the LEFT lamp (Nate: 10 showed as 01 when tens
   were driven on PG0). Tens → digit 2 (left), ones → digit 1 (right).

   Fast mux for persistence of vision (OEM-like):
     blank → short OD settle shift → select low → TIM4 2 ms hold
     Cycle digit1 → LED → digit2 continuously (~6 ms/frame).
     TIM4 UG only at init (no per-slot UG — that bug ended holds early).
   Count steps every 500 × 2 ms slot holds = 1000 ms wall time.
   Mux never pauses for the count update.

   Glyphs: SEG_* “on” bits, then SEGMENT_ACTIVE_LOW invert on shift.
*/

#include "stm8s105.h"
#include "display_map.h"

#define SLOT_DIGIT_1   0
#define SLOT_LED_GROUP 1
#define SLOT_DIGIT_2   2

/* Short OD rise (tens of µs), not 5 ms — needed for ≤2 ms slots. */
#define PE1_RISE_SPINS 200u

/* 500 × 2 ms slot holds = 1000 ms wall time per count step. */
#define SLOTS_PER_SECOND 500u

#define BIT_SET(reg, mask) \
    ((reg) = (unsigned char)((reg) | (unsigned char)(mask)))
#define BIT_CLR(reg, mask) \
    ((reg) = (unsigned char)((reg) & (unsigned char)~(unsigned char)(mask)))

static unsigned char g_pat_d1;  /* PG0 / right digit (ones) */
static unsigned char g_pat_d2;  /* PC7 / left digit (tens) */
static unsigned char g_pat_led;
static unsigned char g_count;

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

static void pe1_write(unsigned char one)
{
    volatile unsigned int spins;

    if (one != 0u) {
        BIT_SET(PE_ODR, 1u << 1);
        spins = PE1_RISE_SPINS;
        while (spins != 0u) {
            spins--;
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

/* MSB first. Active-low: invert so SEG_* “on” bits drive Q low. */
static void shift_msb_first(unsigned char pattern)
{
    unsigned char mask;

#if SEGMENT_ACTIVE_LOW
    pattern = (unsigned char)~pattern;
#endif

    BIT_CLR(PD_ODR, 1u << 0);
    for (mask = 0x80u; mask != 0u; mask = (unsigned char)(mask >> 1)) {
        pe1_write((pattern & mask) != 0u ? 1u : 0u);
        clock_one_bit();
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
    selects_off();
    if (slot == SLOT_DIGIT_1) {
        BIT_SET(PG_CR1, 1u << 0);
        BIT_SET(PG_CR2, 1u << 0);
        BIT_SET(PG_DDR, 1u << 0);
        BIT_CLR(PG_ODR, 1u << 0); /* CN8 pin 4 / PG0 — physical RIGHT */
    } else if (slot == SLOT_LED_GROUP) {
        BIT_SET(PC_CR1, 1u << 6);
        BIT_SET(PC_CR2, 1u << 6);
        BIT_SET(PC_DDR, 1u << 6);
        BIT_CLR(PC_ODR, 1u << 6); /* CN8 pin 6 / PC6 */
    } else {
        BIT_SET(PC_CR1, 1u << 7);
        BIT_SET(PC_CR2, 1u << 7);
        BIT_SET(PC_DDR, 1u << 7);
        BIT_CLR(PC_ODR, 1u << 7); /* CN8 pin 5 / PC7 — physical LEFT */
    }
}

/*
   TIM4: HSI 16 MHz, PSCR=/128 → 125 kHz, ARR=249 → 2.000 ms/UIF.
   UG only at init. Per-slot wait: CNTR=0, clear UIF, wait UIF.
*/
static void timer_init_2ms(void)
{
    CLK_PCKENR1 = 0xFF;
    TIM4_CR1 = 0x00;
    TIM4_PSCR = 7;
    TIM4_ARR = (unsigned char)(250u - 1u);
    TIM4_CNTR = 0x00;
    TIM4_EGR = TIM4_EGR_UG;
    TIM4_SR = 0x00;
    TIM4_CR1 = TIM4_CR1_CEN;
}

static void hold_select_low_2ms(void)
{
    TIM4_CNTR = 0x00;
    TIM4_SR = 0x00;
    while ((TIM4_SR & TIM4_SR_UIF) == 0u) {
    }
    TIM4_SR = 0x00;
}

static void refresh_slot(unsigned char pattern, unsigned char slot)
{
    selects_off();
    shift_msb_first(pattern);
    BIT_CLR(PD_ODR, 1u << 0);
    pe1_write(1u);
    select_slot(slot);
    hold_select_low_2ms();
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

static void apply_count(unsigned char n)
{
    unsigned char tens;
    unsigned char ones;
    unsigned char even;

    tens = (unsigned char)(n / 10u);
    ones = (unsigned char)(n % 10u);
    even = ((n & 1u) == 0u) ? 1u : 0u;

    /* Left = digit 2 (PC7) = tens; right = digit 1 (PG0) = ones. */
    g_pat_d2 = DIGIT_FONT[tens];
    g_pat_d1 = DIGIT_FONT[ones];

    if (even != 0u) {
        /* Even: heat; DP on digit-1 select (physical right). */
        g_pat_d1 = (unsigned char)(g_pat_d1 | SEG_DP);
        g_pat_led = LED9_RED_HEAT;
    } else {
        /* Odd: cool; DP on digit-2 select (physical left). */
        g_pat_d2 = (unsigned char)(g_pat_d2 | SEG_DP);
        g_pat_led = LED7_BLUE;
    }
}

void main(void)
{
    unsigned int slot_ticks;

    outputs_safe();
    clock_hsi_16mhz();
    timer_init_2ms();

    selects_off();
    shift_msb_first(0x00u);
    selects_off();

    g_count = 0u;
    apply_count(g_count);
    slot_ticks = 0u;

    for (;;) {
        /* Continuous mux — never stop for the 1 s count step. */
        BIT_SET(PB_ODR, 1u << 7);
        refresh_slot(g_pat_d1, SLOT_DIGIT_1);
        slot_ticks++;
        refresh_slot(g_pat_led, SLOT_LED_GROUP);
        slot_ticks++;
        refresh_slot(g_pat_d2, SLOT_DIGIT_2);
        slot_ticks++;
        BIT_CLR(PB_ODR, 1u << 7);

        if (slot_ticks >= SLOTS_PER_SECOND) {
            slot_ticks = 0u;
            g_count++;
            if (g_count > 99u) {
                g_count = 0u;
            }
            apply_count(g_count);
        }

        spin_n(1u);
    }
}
