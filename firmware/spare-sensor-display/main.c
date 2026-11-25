/* Spare-board solid 8+DP diagnostic — restore working display drive.

   Nate: previous DIAG_SOLID_8 mux build left ALL segments dark (same
   class as blank-after-flash: selects not low / SWIM halt / bad mux).

   This build copies the proven static-0xFF path:
     1. selects_off (all HIGH)
     2. shift 0xFF with PE1 true open-drain settle before each clock
     3. assert BOTH digit selects LOW (PG0 + PC7) and hold
   Pattern 0xFF = a–g + dp (solid 8 with DP) on the Light Test map.
   LED group select stays HIGH (off) so the check is digits only.
   Periodically re-shift and re-assert selects. PB7 blinks as heartbeat.

   Bench (spare only):
     Korad 12 V on EC6+; ST-LINK SWIM/GND/RST only (+5 V DISCONNECTED).
     stm8flash write + verify + -R. No unlock.
*/

#include "stm8s105.h"
#include "display_map.h"

#define BIT_SET(reg, mask) \
    ((reg) = (unsigned char)((reg) | (unsigned char)(mask)))
#define BIT_CLR(reg, mask) \
    ((reg) = (unsigned char)((reg) & (unsigned char)~(unsigned char)(mask)))

/* Solid 8 + DP = all Q bits (Q0=a … Q7=dp). */
#define PATTERN_8_DP  0xFFu

/* Slow enough for PE1 OD pull-up to rise before the rising clock. */
#define SHIFT_PHASE_MS  5u
/* How long both digit selects stay low before a refresh. */
#define HOLD_MS         2000u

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

/* MSB first: bit7 → Q7, bit0 → Q0 (same as Light Test walk). */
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

/* Both digit selects LOW (active). LED group stays HIGH (off).
   Re-assert DDR/CR1/CR2 so the pins are strong push-pull lows. */
static void selects_both_digits_on(void)
{
    BIT_SET(PG_CR1, 1u << 0);
    BIT_SET(PG_CR2, 1u << 0);
    BIT_SET(PG_DDR, 1u << 0);
    BIT_CLR(PG_ODR, 1u << 0); /* digit 1, CN8 pin 4 LOW */

    BIT_SET(PC_CR1, (1u << 6) | (1u << 7));
    BIT_SET(PC_CR2, (1u << 6) | (1u << 7));
    BIT_SET(PC_DDR, (1u << 6) | (1u << 7));
    BIT_SET(PC_ODR, 1u << 6);               /* LED group, CN8 pin 6 HIGH */
    BIT_CLR(PC_ODR, 1u << 7);               /* digit 2, CN8 pin 5 LOW */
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
    BIT_SET(PD_ODR, 1u << 2); /* fan PWM idle high = off */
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
}

/* Blank → shift 0xFF → both digit selects LOW. */
static void load_and_hold_digits(void)
{
    selects_off();
    shift_msb_first(PATTERN_8_DP);
    BIT_CLR(PD_ODR, 1u << 0);
    pe1_write(1u);

    /* Explicit assert: digit1 (PG0) and digit2 (PC7) driven low. */
    selects_both_digits_on();
}

void main(void)
{
    outputs_safe();
    clock_hsi_16mhz();
    selects_off();

    for (;;) {
        load_and_hold_digits();
        /* Hold with selects already low; PB7 high = holding. */
        BIT_SET(PB_ODR, 1u << 7);
        wait_ms(HOLD_MS);
        BIT_CLR(PB_ODR, 1u << 7);
        /* Re-assert selects mid-hold in case anything floated. */
        selects_both_digits_on();
        wait_ms(HOLD_MS);
    }
}
