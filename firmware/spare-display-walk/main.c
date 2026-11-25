/* Spare-board display multiplex — match original duty cycle.

   Nate scoped select high ~91% on our prior build vs ~67% on a
   working board (active-low → ~33% low per digit = one of three
   equal slots). The PE1 pull-up settle was spending milliseconds
   with all selects off and starving the on-time.

   Target (AGENT_CONTEXT): 6 ms cycle, three 2 ms slots in order
   digit1 → LED group → digit2. Shift during blanking (selects
   high) so each select is low ~2 ms of ~6 ms (~33% low / ~67% high).

   Pattern: 0xFF every slot (all '164 outputs high).
   Bit order: LSB first (bit 0 → Q7). Irrelevant for 0xFF.
   PE1: true open-drain; release once, short settle, eight clocks.
   PE1 CR1=1 is a no-op electrically on this silicon (still OD).

   SWIM: stm8flash … -w … && … -v … && … -R

   Prefer Korad 12 V on EC6+ if ST-LINK +5 V is weak for LEDs.
   Clock: HSI 16 MHz. TIM4 times the 2 ms slot on-time.
*/

#include "stm8s105.h"
#include "display_map.h"

#define SLOT_DIGIT_1   0
#define SLOT_LED_GROUP 1
#define SLOT_DIGIT_2   2
#define SLOT_COUNT     3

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

/* Short edge gap (~1–2 µs at 16 MHz). Original burst ~1.6 µs. */
static void pause_edges(void)
{
    volatile unsigned char spins;

    spins = 8;
    while (spins != 0u) {
        spins--;
    }
}

/*
   PE1 pull-up settle inside blanking only. Keep this short so the
   select on-time stays ~2 ms of a ~6 ms cycle. ~200 spins ≈ tens
   of µs at 16 MHz — enough for 19.5 k through the cable, not ms.
*/
#define PE1_RISE_SPINS 200u

static void pe1_release_and_settle(void)
{
    volatile unsigned int spins;

    BIT_SET(PE_ODR, 1u << 1);
    spins = PE1_RISE_SPINS;
    while (spins != 0u) {
        spins--;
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

/* 0xFF: release once, settle, eight rising clocks. Selects must
   already be off (blanking). Burst stays well under 100 µs. */
static void shift_all_ones(void)
{
    unsigned char i;

    BIT_CLR(PD_ODR, 1u << 0);
    pe1_release_and_settle();
    for (i = 0u; i < 8u; i++) {
        clock_one_bit();
    }
}

static void selects_off(void)
{
    BIT_SET(PG_ODR, 1u << 0);
    BIT_SET(PC_ODR, (1u << 6) | (1u << 7));
}

static void select_slot(unsigned char slot)
{
    if (slot == SLOT_DIGIT_1) {
        BIT_CLR(PG_ODR, 1u << 0);
    } else if (slot == SLOT_LED_GROUP) {
        BIT_CLR(PC_ODR, 1u << 6);
    } else {
        BIT_CLR(PC_ODR, 1u << 7);
    }
}

/*
   TIM4: fMASTER 16 MHz, PSCR=7 → /128 → 125 kHz (8 µs/tick).
   ARR=249 → 250 ticks = 2.000 ms. One UIF per select on-time.
*/
static void timer_slot_start(void)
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

/* Start a fresh 2 ms slot period (blanking + on-time share it). */
static void slot_period_begin(void)
{
    TIM4_CR1 = 0x00;
    TIM4_CNTR = 0x00;
    TIM4_SR = 0x00;
    TIM4_EGR = TIM4_EGR_UG;
    TIM4_SR = 0x00;
    TIM4_CR1 = TIM4_CR1_CEN;
}

static void slot_period_end(void)
{
    while ((TIM4_SR & TIM4_SR_UIF) == 0u) {
    }
    TIM4_SR = 0x00;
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

    for (n = 0u; n < 10u; n++) {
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
    unsigned char slot;
    unsigned int heartbeat;

    (void)sizeof(map_q_check);

    outputs_safe();
    clock_hsi_16mhz();
    timer_slot_start();

    heartbeat = 0u;
    for (;;) {
        for (slot = 0u; slot < SLOT_COUNT; slot++) {
            /* Each slot is exactly 2 ms: short blanking+shift, then
               select low for the rest → ~33% low / ~67% high. */
            slot_period_begin();
            selects_off();
            shift_all_ones();
            select_slot(slot);
            slot_period_end();
        }
        /* PB7 ~1 Hz: 83 × 6 ms ≈ 0.5 s per edge. */
        heartbeat++;
        if (heartbeat >= 83u) {
            heartbeat = 0u;
            if ((PB_ODR & (1u << 7)) != 0u) {
                BIT_CLR(PB_ODR, 1u << 7);
            } else {
                BIT_SET(PB_ODR, 1u << 7);
            }
        }
    }
}
