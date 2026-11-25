/* Spare-board display multiplex blast (probe-off test).

   Nate: long holds with OD data stayed dark; scope on a select
   briefly lit a digit. This build matches the original refresh
   style and removes OD rise-time from the path for one test:

     1. Continuous multiplex forever: every ~2 ms slot re-shift
        0xFF, then enable one select (digit1 → LED → digit2).
     2. LSB-first bit order (bit 0 clocked first → ends in Q7).
        For 0xFF order does not change the pattern; the flip is
        here so a later walk is not stuck on one convention.
     3. PE1: STM8S105 PE1 is silicon true open-drain — it cannot
        push high even if CR1=1. This build still sets CR1=1 as a
        documented TEST attempt, but highs always come from the
        ~19.5 k board pull-up. For 0xFF we release PE1 once, wait
        for the pull-up, then clock eight times so every sample
        sees a settled high.

   SWIM: after flash/verify always
     stm8flash -c stlinkv2 -p 'stm8s105?6' -R

   Prefer Korad 12 V on EC6+ (0.3 A limit) if ST-LINK +5 V alone
   cannot supply the LED current.

   Clock: HSI 16 MHz. Busy-wait timing.
*/

#include "stm8s105.h"
#include "display_map.h"

#define SLOT_DIGIT_1   0
#define SLOT_LED_GROUP 1
#define SLOT_DIGIT_2   2
#define SLOT_COUNT     3

/* Original display: 2 ms per slot, 6 ms full cycle. */
#define SLOT_MS 2u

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

/*
   TEST ONLY: ask CR1 for push-pull. On STM8S105 PE1 the pad is
   still true open-drain; highs need the board pull-up. Leave 0
   in production-facing code.
*/
#define PE1_PUSHPULL_TEST 1

/* Extra settle after releasing PE1 so the 19.5 k pull-up can rise
   through the CN1 cable before any rising clock (~0.5 ms @ 16 MHz). */
#define PE1_RISE_SPINS 8000u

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

static void pause_edges(void)
{
    volatile unsigned char spins;

    spins = 16;
    while (spins != 0u) {
        spins--;
    }
}

static void pe1_release_and_settle(void)
{
    volatile unsigned int spins;

    BIT_SET(PE_ODR, 1u << 1);
    spins = PE1_RISE_SPINS;
    while (spins != 0u) {
        spins--;
    }
}

static void pe1_data(unsigned char one)
{
    if (one != 0u) {
        pe1_release_and_settle();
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

/*
   LSB-first: bit 0 sent first → ends in Q7; bit 7 last → Q0.
   0xFF fast path: release once, settle, eight clocks (all 1s).
*/
static void shift_pattern_lsb_first(unsigned char pattern)
{
    unsigned char i;
    unsigned char mask;

    BIT_CLR(PD_ODR, 1u << 0);

    if (pattern == 0xFFu) {
        pe1_release_and_settle();
        for (i = 0u; i < 8u; i++) {
            clock_one_bit();
        }
        return;
    }

    mask = 0x01u;
    for (i = 0u; i < 8u; i++) {
        pe1_data((pattern & mask) != 0u ? 1u : 0u);
        clock_one_bit();
        mask = (unsigned char)(mask << 1);
    }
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
    if (slot == SLOT_DIGIT_1) {
        BIT_CLR(PG_ODR, 1u << 0);
    } else if (slot == SLOT_LED_GROUP) {
        BIT_CLR(PC_ODR, 1u << 6);
    } else {
        BIT_CLR(PC_ODR, 1u << 7);
    }
}

/* One multiplex slot: selects off → shift → one select on → dwell. */
static void mux_slot(unsigned char pattern, unsigned char slot)
{
    selects_off();
    shift_pattern_lsb_first(pattern);
    select_slot(slot);
    wait_ms(SLOT_MS);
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

    /* PE1: TEST push-pull, else true open-drain released. */
    BIT_SET(PE_ODR, 1u << 1);
#if PE1_PUSHPULL_TEST
    BIT_SET(PE_CR1, 1u << 1);
    BIT_SET(PE_CR2, 1u << 1);
#else
    BIT_CLR(PE_CR1, 1u << 1);
    BIT_CLR(PE_CR2, 1u << 1);
#endif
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

    heartbeat = 0u;
    for (;;) {
        /* Forever: refresh 0xFF every slot like the original UX. */
        for (slot = 0u; slot < SLOT_COUNT; slot++) {
            mux_slot(0xFFu, slot);
        }
        /* PB7 toggles about every 0.5 s (250 cycles × 6 ms). */
        heartbeat++;
        if (heartbeat >= 250u) {
            heartbeat = 0u;
            if ((PB_ODR & (1u << 7)) != 0u) {
                BIT_CLR(PB_ODR, 1u << 7);
            } else {
                BIT_SET(PB_ODR, 1u << 7);
            }
        }
    }
}
