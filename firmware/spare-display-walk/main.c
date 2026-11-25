/* Spare-board display walk.

   Lights one 74HC164 output at a time, on one display slot at a
   time, so the segment map can be written down by watching.
   No continuity tracing. Does not program the chip.

   Order, after a dark pause: Q0 on digit 1, Q0 on the LED group,
   Q0 on digit 2, then the same three slots for Q1, through Q7.
   Each lit step holds for SLOT_DWELL_MS (about one second).

   The '164 has no latch. Every step does this:
     1. All three selects high (off).
     2. Shift eight bits, one of them set.
     3. Pull that slot's select low.
   The '164 samples data on the clock's rising edge.

   Crystal: 11.0592 MHz. Safe levels are driven before the crystal
   is started, and again they are the levels a reset must reach.
*/

#include "stm8s105.h"
#include "display_map.h"

#define SLOT_DIGIT_1   0
#define SLOT_LED_GROUP 1
#define SLOT_DIGIT_2   2
#define SLOT_COUNT     3
#define Q_COUNT        8

/* Output latch, then push-pull or open-drain, then direction.
   The latch is set first so the pin does not glitch when it
   becomes an output. */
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

/* A few microseconds at 11.0592 MHz. The '164 only needs tens of
   nanoseconds. This just keeps the edges apart on the CN1 cable.
   The original burst was about 1.6 us. This pause was not measured
   on this board. */
static void pause_edges(void)
{
    volatile unsigned char spins;

    spins = 4;
    while (spins != 0u) {
        spins--;
    }
}

/* Bit 0 of pattern is Q0 and bit 7 is Q7.
   The '164 shifts toward Q7: the first bit clocked ends in Q7,
   and the last bit clocked ends in Q0. Send bit 7 first.

   Q0 (pattern 0x01) goes out as 0,0,0,0,0,0,0,1.
   Q3 (pattern 0x08) goes out as 0,0,0,0,1,0,0,0. */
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
        pause_edges();
        BIT_SET(PD_ODR, 1u << 0);
        pause_edges();
        BIT_CLR(PD_ODR, 1u << 0);
        pause_edges();
    }
}

static void selects_off(void)
{
    BIT_SET(PG_ODR, 1u << 0);
    BIT_SET(PC_ODR, (1u << 6) | (1u << 7));
}

static void show_output(unsigned char q, unsigned char slot)
{
    selects_off();
    shift_pattern((unsigned char)(1u << q));
    if (slot == SLOT_DIGIT_1) {
        BIT_CLR(PG_ODR, 1u << 0);
    } else if (slot == SLOT_LED_GROUP) {
        BIT_CLR(PC_ODR, 1u << 6);
    } else {
        BIT_CLR(PC_ODR, 1u << 7);
    }
}

/* Off levels, before any clock starts.
   ULN2003A: a high on its input turns the relay on, so off is low.
   Fan PWM on PD2 is active low, so off is a steady high.
   Selects are active low, so off is high.
   PE1 is a true open-drain pin. Releasing it (latch high, no
   pull-up in the chip) lets the 19.5 k pull-up on the display
   board make the data 1.

   PD1 is SWIM (PROG1). Its reset pull-up is left alone. */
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

    /* PA4 pin 9: ULN IN2, RLY3, CN5. Off. PA6 pin 11: ULN IN1,
       RLY2, CN3. Off. PA1 and PA2 stay the crystal pins. */
    BIT_CLR(PA_ODR, (1u << 4) | (1u << 6));
    BIT_SET(PA_CR1, (1u << 4) | (1u << 6));
    BIT_SET(PA_DDR, (1u << 4) | (1u << 6));

    /* PB4 pin 17: ULN IN3, RLY1, water valve. Off.
       PB1 pin 20: ULN spare, CN7. Off.
       PB0, PB2, PB3, PB5, PB6, PB7 stay inputs. */
    BIT_CLR(PB_ODR, (1u << 1) | (1u << 4));
    BIT_SET(PB_CR1, (1u << 1) | (1u << 4));
    BIT_SET(PB_DDR, (1u << 1) | (1u << 4));

    /* PC6 pin 30: LED-group select, off (high).
       PC7 pin 31: digit 2 select, off (high).
       The button pins stay inputs. */
    BIT_SET(PC_ODR, (1u << 6) | (1u << 7));
    BIT_SET(PC_CR1, (1u << 6) | (1u << 7));
    BIT_SET(PC_DDR, (1u << 6) | (1u << 7));

    /* PD0 pin 37: '164 clock, idle low.
       PD2 pin 39: fan PWM, held high (off). Not a pulse.
       PD3 pin 40 and PD7 pin 44: ULN spares, CN7, off.
       PD4 pin 41: RS-485 transmit enable, low (not transmitting).
       PD1 (SWIM) is not included. */
    BIT_CLR(PD_ODR, (1u << 0) | (1u << 3) | (1u << 4) | (1u << 7));
    BIT_SET(PD_ODR, 1u << 2);
    BIT_SET(PD_CR1, (1u << 0) | (1u << 2) | (1u << 3) | (1u << 4) | (1u << 7));
    BIT_SET(PD_DDR, (1u << 0) | (1u << 2) | (1u << 3) | (1u << 4) | (1u << 7));

    /* PE1 pin 35: '164 data, true open-drain, released.
       PE6 (buzzer) is left as an input. Its on-level is not known. */
    BIT_SET(PE_ODR, 1u << 1);
    BIT_CLR(PE_CR1, 1u << 1);
    BIT_SET(PE_DDR, 1u << 1);

    /* PG0 pin 32: digit 1 select, off (high).
       PG1 pin 33: ULN spare, CN7, off. */
    BIT_SET(PG_ODR, 1u << 0);
    BIT_CLR(PG_ODR, 1u << 1);
    BIT_SET(PG_CR1, (1u << 0) | (1u << 1));
    BIT_SET(PG_DDR, (1u << 0) | (1u << 1));
}

/* Runs from the reset startup, before main(). Return 0 so the
   normal (empty) data setup still runs. */
unsigned char __sdcc_external_startup(void)
{
    outputs_safe();
    return 0;
}

static void clock_to_crystal(void)
{
    /* Enable the crystal first, while the CPU is still on the
       internal clock. Switch only after the crystal is ready.
       If it never starts, this waits here. The outputs are already
       in the off levels from outputs_safe(). */
    CLK_ECKR = (unsigned char)(CLK_ECKR | CLK_ECKR_HSEEN);
    while ((CLK_ECKR & CLK_ECKR_HSERDY) == 0u) {
    }
    CLK_SWR = CLK_SOURCE_HSE;
    CLK_SWCR = (unsigned char)(CLK_SWCR | CLK_SWCR_SWEN);
    while (CLK_CMSR != CLK_SOURCE_HSE) {
    }

    /* CPU divider stays /1. The reset value also divides the
       internal oscillator by 8. That divider does not apply to
       the crystal. Writing 0 makes the register match the clock
       we are actually using: 11.0592 MHz. */
    CLK_CKDIVR = 0x00;
    CLK_SWCR = (unsigned char)(CLK_SWCR & (unsigned char)~CLK_SWCR_SWIF);
}

/* TIM4 has no output pin, so the dwell timer cannot wiggle a ULN
   or fan pin. PD3 is TIM2's channel, which is why TIM2 is not used.

   fMASTER is 11059200 Hz. Prescaler 128 gives 86400 Hz.
   86 counts is 86/86400 s = 0.995370 ms. That is the closest
   this 8-bit timer can come to 1 ms. SLOT_DWELL_MS of 1000 is
   therefore about 0.995 s, not a measured one-second mark. */
static void timer_start(void)
{
    TIM4_CR1 = 0x00;
    TIM4_PSCR = 7;
    TIM4_ARR = (unsigned char)(86u - 1u);
    TIM4_CNTR = 0x00;
    TIM4_EGR = TIM4_EGR_UG;
    TIM4_SR = 0x00;
    TIM4_CR1 = TIM4_CR1_CEN;
}

static void wait_ms(unsigned int ms)
{
    TIM4_SR = 0x00;
    while (ms != 0u) {
        while ((TIM4_SR & TIM4_SR_UIF) == 0u) {
        }
        TIM4_SR = 0x00;
        ms--;
    }
}

void main(void)
{
    unsigned char q;
    unsigned char slot;

    (void)sizeof(map_q_check);

    outputs_safe();
    clock_to_crystal();
    timer_start();

    for (;;) {
        selects_off();
        shift_pattern(0);
        wait_ms(CYCLE_GAP_MS);
        for (q = 0; q < Q_COUNT; q++) {
            for (slot = 0; slot < SLOT_COUNT; slot++) {
                show_output(q, slot);
                wait_ms(SLOT_DWELL_MS);
            }
        }
    }
}
