/* Spare-board display blast + heartbeat.

   Bench note: Nate saw CN8 pin 4 fluctuate with no lamps, but a
   scope on pin 4 made a digit light for ~1 s. Probe loading was
   changing settle/crosstalk. This build:
     - drives selects as strong push-pull (CR1 + CR2)
     - settles long after the '164 shift before enabling a select
     - leaves PE1 released (pull-up high) while a select is on, so
       a spurious clock still shifts in 1s
     - holds each select low for several seconds with 0xFF loaded

   SWIM: after flash/verify always
     stm8flash -c stlinkv2 -p 'stm8s105?6' -R

   Clock: HSI 16 MHz only. Busy-wait timing (no TIM4).

   Pins:
     PE1 pin 35  '164 data   true OD: DDR=1 CR1=0;
                 ODR=0 low, ODR=1 release (19.5 k pull-up)
     PD0 pin 37  '164 clock  push-pull, idle low, rising sample
     PG0 pin 32  digit 1 select     active low push-pull
     PC6 pin 30  LED-group select   active low push-pull
     PC7 pin 31  digit 2 select     active low push-pull
     PB7 pin 14  debug heartbeat    push-pull

   '164: MSB (bit 7) is clocked first and ends in Q7.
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

/* Slow phases: OD pull-up rise + meter-visible edges. */
#define SHIFT_PHASE_MS   200u
/* Quiet time after last clock before touching a select. */
#define POST_SHIFT_MS    100u
/* Hold one select low with 0xFF still in the '164. */
#define SELECT_HOLD_MS   5000u

/* Keep clock idle low and data released high so a cable glitch
   on PD0 clocks another 1, not a 0. */
static void shift_bus_idle_ones(void)
{
    BIT_CLR(PD_ODR, 1u << 0);
    BIT_SET(PE_ODR, 1u << 1);
}

/* Bit 7 first → Q7. Long settle before each rising clock. */
static void shift_pattern(unsigned char pattern)
{
    unsigned char mask;

    BIT_CLR(PD_ODR, 1u << 0);
    for (mask = 0x80u; mask != 0u; mask >>= 1) {
        if ((pattern & mask) != 0u) {
            BIT_SET(PE_ODR, 1u << 1);
        } else {
            BIT_CLR(PE_ODR, 1u << 1);
        }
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
    /* Re-assert strong push-pull high (off). */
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
    wait_ms(20);
    shift_bus_idle_ones();

    if (slot == SLOT_DIGIT_1) {
        BIT_CLR(PG_ODR, 1u << 0);
    } else if (slot == SLOT_LED_GROUP) {
        BIT_CLR(PC_ODR, 1u << 6);
    } else {
        BIT_CLR(PC_ODR, 1u << 7);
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

    /* Selects: push-pull, fast slope, off = high. */
    BIT_SET(PC_ODR, (1u << 6) | (1u << 7));
    BIT_SET(PC_CR1, (1u << 6) | (1u << 7));
    BIT_SET(PC_CR2, (1u << 6) | (1u << 7));
    BIT_SET(PC_DDR, (1u << 6) | (1u << 7));

    /* PD0 clock: push-pull fast, idle low. */
    BIT_CLR(PD_ODR, (1u << 0) | (1u << 3) | (1u << 4) | (1u << 7));
    BIT_SET(PD_ODR, 1u << 2);
    BIT_SET(PD_CR1, (1u << 0) | (1u << 2) | (1u << 3) | (1u << 4) | (1u << 7));
    BIT_SET(PD_CR2, 1u << 0);
    BIT_SET(PD_DDR, (1u << 0) | (1u << 2) | (1u << 3) | (1u << 4) | (1u << 7));

    /* PE1 true open-drain data, released. */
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

static void pb7_toggle(void)
{
    if ((PB_ODR & (1u << 7)) != 0u) {
        BIT_CLR(PB_ODR, 1u << 7);
    } else {
        BIT_SET(PB_ODR, 1u << 7);
    }
}

void main(void)
{
    unsigned char slot;

    (void)sizeof(map_q_check);

    outputs_safe();
    clock_hsi_16mhz();

    BIT_SET(PB_ODR, 1u << 7);
    wait_ms(10);
    BIT_CLR(PB_ODR, 1u << 7);

    for (;;) {
        /* Load all ones once. Do not re-shift between selects. */
        selects_off();
        shift_pattern(0xFFu);
        /* shift_pattern already idles PE1 released + PD0 low and
           waits POST_SHIFT_MS. */

        for (slot = 0; slot < SLOT_COUNT; slot++) {
            select_slot(slot);
            pb7_toggle();
            /* Hold for seconds with no probe needed to see lamps. */
            wait_ms(SELECT_HOLD_MS);
            /* Re-assert idle ones in case of cable glitches. */
            shift_bus_idle_ones();
        }

        selects_off();
        shift_pattern(0x00u);
        /* After zeros, leave data low; still park clock low. */
        BIT_CLR(PD_ODR, 1u << 0);
        BIT_CLR(PE_ODR, 1u << 1);
        pb7_toggle();
        wait_ms(1000);
    }
}
