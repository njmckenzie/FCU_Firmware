/* Spare-board segment walk — map Q0–Q7 by eye.

   One '164 output at a time, ~1 s per lamp. For each Qn:
     digit 1 → LED group → digit 2
   then the next Q. Dark pause before Q0 marks the cycle start.

   Drive lessons from the static-FF / select-settle work:
     - PE1 true open-drain with settle before each rising clock
     - blank (all selects high) before shifting and before each select
     - then one select low; never leave selects stuck high
     - after shift: PE1 released, PD0 idle low
     - strong push-pull selects (CR1 + CR2)
     - HSI 16 MHz (no HSE hang); busy-wait ms

   Bench (spare board only):
     Korad 12 V on EC6; ST-LINK SWIM/GND/RST only (+5 V DISCONNECTED).
     After write: verify, then stm8flash … -R so the MCU runs.
*/

#include "stm8s105.h"
#include "display_map.h"

#define SLOT_DIGIT_1   0
#define SLOT_LED_GROUP 1
#define SLOT_DIGIT_2   2
#define SLOT_COUNT     3
#define Q_COUNT        8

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

/* OD pull-up through the CN1 cable needs ms, not µs. */
#define SHIFT_PHASE_MS  5u
#define POST_SHIFT_MS   20u
#define BLANK_MS        20u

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

static void pe1_write(unsigned char one)
{
    if (one != 0u) {
        /* Release true open-drain; board pull-up = logic 1. */
        BIT_SET(PE_ODR, 1u << 1);
    } else {
        BIT_CLR(PE_ODR, 1u << 1);
    }
}

static void shift_bus_idle_ones(void)
{
    BIT_CLR(PD_ODR, 1u << 0);
    pe1_write(1u);
}

/* Bit 7 first → ends in Q7; last bit clocked ends in Q0. */
static void shift_pattern(unsigned char pattern)
{
    unsigned char mask;

    BIT_CLR(PD_ODR, 1u << 0);
    for (mask = 0x80u; mask != 0u; mask = (unsigned char)(mask >> 1)) {
        pe1_write((pattern & mask) != 0u ? 1u : 0u);
        wait_ms(SHIFT_PHASE_MS);
        BIT_SET(PD_ODR, 1u << 0);
        wait_ms(SHIFT_PHASE_MS);
        BIT_CLR(PD_ODR, 1u << 0);
        wait_ms(SHIFT_PHASE_MS);
    }
    shift_bus_idle_ones();
    wait_ms(POST_SHIFT_MS);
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
    wait_ms(BLANK_MS);
    shift_bus_idle_ones();

    if (slot == SLOT_DIGIT_1) {
        BIT_CLR(PG_ODR, 1u << 0); /* CN8 pin 4 / PG0 — Digit 1 RIGHT */
    } else if (slot == SLOT_LED_GROUP) {
        BIT_CLR(PC_ODR, 1u << 6); /* CN8 pin 6 / PC6 */
    } else {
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

/* PB7: (q+1) short blinks at the start of each Q so Nate can
   keep place without a probe. */
static void pb7_mark_q(unsigned char q)
{
    unsigned char n;

    BIT_CLR(PB_ODR, 1u << 7);
    wait_ms(200u);
    for (n = 0u; n <= q; n++) {
        BIT_SET(PB_ODR, 1u << 7);
        wait_ms(80u);
        BIT_CLR(PB_ODR, 1u << 7);
        wait_ms(80u);
    }
    wait_ms(200u);
}

void main(void)
{
    unsigned char q;
    unsigned char slot;

    (void)sizeof(map_q_check);

    outputs_safe();
    clock_hsi_16mhz();

    for (;;) {
        selects_off();
        shift_pattern(0x00u);
        wait_ms(CYCLE_GAP_MS);

        for (q = 0u; q < Q_COUNT; q++) {
            selects_off();
            pb7_mark_q(q);
            /* One bit high: pattern 1<<q. Shift once, then visit
               all three selects without re-shifting. */
            shift_pattern((unsigned char)(1u << q));

            for (slot = 0u; slot < SLOT_COUNT; slot++) {
                select_slot(slot);
                wait_ms(SLOT_DWELL_MS);
                selects_off();
                shift_bus_idle_ones();
                wait_ms(BLANK_MS);
            }
        }
    }
}
