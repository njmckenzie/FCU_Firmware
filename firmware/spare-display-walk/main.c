/* Spare-board static '164 blast — prove data/clock, not mux.

   Nate: selects duty OK (~75% improving), Korad 12 V, ST-LINK +5
   off, draw ~0.023–0.03 A, no lamps → LED current missing →
   74HC164 data path wrong (or empty).

   This build does NOT multiplex. It:
     1. Shifts 0xFF slowly (scopeable data/clock on CN8 pin 2/3).
     2. Pulls ALL three selects LOW together for several seconds
        (digit1 + LED group + digit2 on at once with all Q high).
     3. Alternates MSB-first vs LSB-first every hold so a wrong
        bit-order theory can be ruled in/out (0xFF is identical
        either way electrically — both are all ones — so if still
        dark, order is not the issue; the shift/levels are).

   For 0xFF, MSB vs LSB cannot change Q outputs. The alternate is
   still done so the shift routine itself is exercised both ways
   and so a later non-0xFF pattern can reuse it. If lamps appear,
   data/clock/selects are fundamentally OK.

   Scope (vs working board during a shift burst):
     CN8 pin 2  '164 data (PE1 OD + pull-up) — should sit ~5 V for
                 every bit of 0xFF after settle; low if we shifted 0.
     CN8 pin 3  '164 clock (PD0) — eight rising edges per load.
     CN8 pin 4/5/6  selects — during HOLD all three stay LOW.

   SWIM flash (board on Korad; ST-LINK SWIM/GND/RST only, no +5):
     stm8flash -c stlinkv2 -p 'stm8s105?6' -w build/main.ihx
     stm8flash -c stlinkv2 -p 'stm8s105?6' -v build/main.ihx
     stm8flash -c stlinkv2 -p 'stm8s105?6' -R

   Clock: HSI 16 MHz. Busy-wait timing.
*/

#include "stm8s105.h"
#include "display_map.h"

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

#define SHIFT_PHASE_MS  100u
#define HOLD_MS         4000u
#define GAP_MS          1000u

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

    BIT_CLR(PD_ODR, 1u << 0);
    for (mask = 0x80u; mask != 0u; mask = (unsigned char)(mask >> 1)) {
        pe1_write((pattern & mask) != 0u ? 1u : 0u);
        clock_pulse();
    }
    pe1_write(1u);
}

/* LSB first: bit0 → Q7, bit7 → Q0. */
static void shift_lsb_first(unsigned char pattern)
{
    unsigned char i;
    unsigned char mask;

    BIT_CLR(PD_ODR, 1u << 0);
    mask = 0x01u;
    for (i = 0u; i < 8u; i++) {
        pe1_write((pattern & mask) != 0u ? 1u : 0u);
        clock_pulse();
        mask = (unsigned char)(mask << 1);
    }
    pe1_write(1u);
}

static void selects_off(void)
{
    BIT_SET(PG_CR1, 1u << 0);
    BIT_SET(PG_DDR, 1u << 0);
    BIT_SET(PG_ODR, 1u << 0);

    BIT_SET(PC_CR1, (1u << 6) | (1u << 7));
    BIT_SET(PC_DDR, (1u << 6) | (1u << 7));
    BIT_SET(PC_ODR, (1u << 6) | (1u << 7));
}

/* ALL selects active (low) together — both digits + LED group. */
static void selects_all_on(void)
{
    BIT_SET(PG_CR1, 1u << 0);
    BIT_SET(PG_DDR, 1u << 0);
    BIT_CLR(PG_ODR, 1u << 0); /* digit 1, CN8 pin 4 */

    BIT_SET(PC_CR1, (1u << 6) | (1u << 7));
    BIT_SET(PC_DDR, (1u << 6) | (1u << 7));
    BIT_CLR(PC_ODR, (1u << 6) | (1u << 7)); /* LED CN8 pin 6, digit2 pin 5 */
}

/* Only digit 1 — fallback style if all-on is too much current. */
static void select_digit1_only(void)
{
    selects_off();
    BIT_CLR(PG_ODR, 1u << 0);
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

static void hold_loaded(unsigned char pattern, unsigned char msb_first)
{
    selects_off();
    if (msb_first != 0u) {
        BIT_SET(PB_ODR, 1u << 7); /* PB7 high = MSB-first */
        shift_msb_first(pattern);
    } else {
        BIT_CLR(PB_ODR, 1u << 7); /* PB7 low = LSB-first */
        shift_lsb_first(pattern);
    }
    BIT_CLR(PD_ODR, 1u << 0);
    pe1_write(1u);

    /* Static: all three selects LOW for seconds (no mux). */
    selects_all_on();
    wait_ms(HOLD_MS);

    /* Digit 1 alone. */
    select_digit1_only();
    wait_ms(HOLD_MS / 2u);

    selects_off();
    wait_ms(GAP_MS);
}

void main(void)
{
    (void)sizeof(map_q_check);

    outputs_safe();
    clock_hsi_16mhz();

    for (;;) {
        /* 0xFF both bit orders. (Identical Q for all-ones.) */
        hold_loaded(0xFFu, 1u);
        hold_loaded(0xFFu, 0u);
        /* 0x00 — if segments are active-low from Q, this would light. */
        hold_loaded(0x00u, 1u);
        /* 0xA5 differs under MSB vs LSB — lights change if bit order matters. */
        hold_loaded(0xA5u, 1u);
        hold_loaded(0xA5u, 0u);
    }
}
