/* Spare-board display blast + heartbeat.

   Bench diagnostic after a blank display with the segment walk.
   Goals:
     1. Toggle PB7 (package pin 14) at about 1 Hz so a meter or
        scope can prove the MCU is running.
     2. Shift 0xFF into the 74HC164 and pull each select LOW in
        turn so every segment/LED that is wired should light.

   SWIM note: stm8flash read/write can leave the CPU halted under
   SWIM even when NRST is high (~4 V). After every flash or verify,
   run: stm8flash -c stlinkv2 -p 'stm8s105?6' -R
   or power-cycle PROG1 +5 V. Without that, PB7 stays dead.

   Clock: HSI only at 16 MHz. The crystal is not used, so a dead
   HSE cannot hang or confuse timing.

   Timing uses a CPU busy-wait, not TIM4, so a stopped timer
   cannot freeze the loop in the dark.

   Earliest proof: __sdcc_external_startup() wiggles PB7 before
   any other init, then returns into the normal blast loop.

   Pin setup (checked against STM8S105 + AGENT_CONTEXT):
     PE1 pin 35  '164 data   true open-drain: DDR=1, CR1=0,
                 ODR=0 pulls low, ODR=1 releases (board pull-up)
     PD0 pin 37  '164 clock  push-pull, idle low, rising edge
     PG0 pin 32  digit 1 select     active low, push-pull
     PC6 pin 30  LED-group select   active low, push-pull
     PC7 pin 31  digit 2 select     active low, push-pull
     PB7 pin 14  debug heartbeat    push-pull

   '164: first bit clocked ends in Q7, last bit ends in Q0.
   For 0xFF every bit is 1, so shift order does not matter.

   PE1 is true open-drain with only a ~19.5 k pull-up on the
   display board. A microsecond pause is not enough for that
   line to rise through the CN1 cable before the clock edge, so
   a fast 0xFF shift can clock in zeros and leave every lamp
   dark while the selects still look fine. This build holds
   data and clock for hundreds of ms so a meter can see them
   and the pull-up has time to rise.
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

/*
   Busy-wait about 1 ms at 16 MHz HSI. Not scope-calibrated.
   Declared early so the slow '164 shift can call it.
*/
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

/* How long each '164 data level and clock phase is held.
   Long enough for a DMM to show CN8 pin 2 / pin 3 moving, and
   for the 19.5 k PE1 pull-up to finish rising before the clock. */
#define SHIFT_PHASE_MS 200u

/* Bit 7 first → Q7, bit 0 last → Q0.
   PE1: ODR=1 releases (pull-up = 1); ODR=0 pulls low. Never
   push-pull high (CR1 stays 0 on this true open-drain pin).
   PD0: rising edge samples data. Clock idles low between bits. */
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
        /* Data setup (and OD rise) before the rising clock. */
        wait_ms(SHIFT_PHASE_MS);
        BIT_SET(PD_ODR, 1u << 0);
        wait_ms(SHIFT_PHASE_MS);
        BIT_CLR(PD_ODR, 1u << 0);
        wait_ms(SHIFT_PHASE_MS);
    }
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

/* Off / safe levels, then display + debug pins as outputs. */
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

    /* PB7 pin 14: debug heartbeat, start low.
       PB4 / PB1: ULN off. */
    BIT_CLR(PB_ODR, (1u << 1) | (1u << 4) | (1u << 7));
    BIT_SET(PB_CR1, (1u << 1) | (1u << 4) | (1u << 7));
    BIT_SET(PB_DDR, (1u << 1) | (1u << 4) | (1u << 7));

    /* PC6 / PC7: selects off (high), push-pull. */
    BIT_SET(PC_ODR, (1u << 6) | (1u << 7));
    BIT_SET(PC_CR1, (1u << 6) | (1u << 7));
    BIT_SET(PC_DDR, (1u << 6) | (1u << 7));

    /* PD0: '164 clock push-pull idle low.
       PD2: fan PWM held high (off). */
    BIT_CLR(PD_ODR, (1u << 0) | (1u << 3) | (1u << 4) | (1u << 7));
    BIT_SET(PD_ODR, 1u << 2);
    BIT_SET(PD_CR1, (1u << 0) | (1u << 2) | (1u << 3) | (1u << 4) | (1u << 7));
    BIT_SET(PD_DDR, (1u << 0) | (1u << 2) | (1u << 3) | (1u << 4) | (1u << 7));

    /* PE1: true open-drain data. CR1 cleared (not push-pull).
       ODR high = released. I2C left off above. */
    BIT_SET(PE_ODR, 1u << 1);
    BIT_CLR(PE_CR1, 1u << 1);
    BIT_SET(PE_DDR, 1u << 1);

    /* PG0: digit 1 select off (high), push-pull. */
    BIT_SET(PG_ODR, 1u << 0);
    BIT_CLR(PG_ODR, 1u << 1);
    BIT_SET(PG_CR1, (1u << 0) | (1u << 1));
    BIT_SET(PG_DDR, (1u << 0) | (1u << 1));
}

/* Busy-wait that works at reset clock (HSI/8 ≈ 2 MHz) or later. */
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

/* First GPIO activity after reset: PB7 only. Runs from crt before
   data init and before main(). If this never shows on a scope, the
   chip is not executing (halted under SWIM, wrong image, etc.). */
static void pb7_earliest_blink(void)
{
    unsigned char n;

    BIT_CLR(PB_ODR, 1u << 7);
    BIT_SET(PB_CR1, 1u << 7);
    BIT_SET(PB_DDR, 1u << 7);

    /* ~10 edges at a visible rate on the reset clock. */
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

/* Stay on HSI at 16 MHz. Do not touch HSE. */
static void clock_hsi_16mhz(void)
{
    CLK_ECKR = (unsigned char)(CLK_ECKR & (unsigned char)~CLK_ECKR_HSEEN);
    CLK_SWCR = 0x00;
    CLK_SWR = CLK_SOURCE_HSI;
    CLK_ICKR = (unsigned char)(CLK_ICKR | CLK_ICKR_HSIEN);
    /* HSIDIV /1, CPUDIV /1 → 16 MHz. */
    CLK_CKDIVR = 0x00;
    /* Keep peripheral clocks on (TIM4 bit included; unused here). */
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

    /* Immediate proof-of-life edge before the long loop. */
    BIT_SET(PB_ODR, 1u << 7);
    wait_ms(10);
    BIT_CLR(PB_ODR, 1u << 7);

    for (;;) {
        /*
           Slow-shift 0xFF (all Q high). During the shift, meter
           CN8 pin 2 (data) stuck high via pull-up and pin 3
           (clock) pulsing low→high→low eight times.
           Then leave Q high and cycle selects so a full digit
           or LED group should light.
        */
        selects_off();
        shift_pattern(0xFFu);

        for (slot = 0; slot < SLOT_COUNT; slot++) {
            select_slot(slot);
            pb7_toggle();
            wait_ms(1000);
        }

        /* Dark: shift zeros, all selects off. Pin 2 should go
           low for each bit; pin 3 still pulses eight times. */
        selects_off();
        shift_pattern(0x00u);
        pb7_toggle();
        wait_ms(1000);
    }
}
