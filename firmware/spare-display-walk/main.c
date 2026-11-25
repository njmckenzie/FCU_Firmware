/* Spare-board display multiplex — selects must actually go low.

   Bug in the prior TIM4 slot code: slot_period_begin() wrote
   TIM4_EGR UG every slot (sets UIF) and/or left the prescaler at
   /1 so the 2 ms period expired during blanking. slot_period_end()
   then returned immediately and CN8 pin 4 looked HIGH 100%.

   Fix: assert the select LOW first, then hold ~2 ms while it stays
   low. Blanking+shift happen before that, short. Expected duty on
   each select ≈ 67% high / 33% low over a ~6 ms cycle.

   Order each slot:
     1. selects_off (all high)
     2. shift 0xFF into the '164 (blanking, <<100 µs)
     3. select_slot — that pin goes LOW (active)
     4. wait ~2 ms with that pin held low
   digit1 → LED → digit2, forever.

   SWIM: stm8flash -w && -v && -R
   Clock: HSI 16 MHz.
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

static void pause_edges(void)
{
    volatile unsigned char spins;

    spins = 8;
    while (spins != 0u) {
        spins--;
    }
}

/* Short OD rise inside blanking only (tens of µs, not ms). */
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
    BIT_SET(PG_CR1, 1u << 0);
    BIT_SET(PG_DDR, 1u << 0);
    BIT_SET(PG_ODR, 1u << 0);

    BIT_SET(PC_CR1, (1u << 6) | (1u << 7));
    BIT_SET(PC_DDR, (1u << 6) | (1u << 7));
    BIT_SET(PC_ODR, (1u << 6) | (1u << 7));
}

/* Drive exactly one select LOW. Re-assert DDR/CR1 so the pin is
   a strong push-pull low for the whole on-time. */
static void select_slot(unsigned char slot)
{
    selects_off();
    if (slot == SLOT_DIGIT_1) {
        BIT_SET(PG_CR1, 1u << 0);
        BIT_SET(PG_DDR, 1u << 0);
        BIT_CLR(PG_ODR, 1u << 0); /* CN8 pin 4 low */
    } else if (slot == SLOT_LED_GROUP) {
        BIT_SET(PC_CR1, 1u << 6);
        BIT_SET(PC_DDR, 1u << 6);
        BIT_CLR(PC_ODR, 1u << 6); /* CN8 pin 6 low */
    } else {
        BIT_SET(PC_CR1, 1u << 7);
        BIT_SET(PC_DDR, 1u << 7);
        BIT_CLR(PC_ODR, 1u << 7); /* CN8 pin 5 low */
    }
}

/*
   Hold ~2 ms while the selected pin stays low.
   TIM4: 16 MHz, PSCR=/128 (loaded once), ARR=249 → 2.000 ms/UIF.
   Do NOT write TIM4_EGR UG here — UG sets UIF and made the old
   wait return immediately (select low for µs → scope shows 100% high).
*/
static void timer_init_2ms(void)
{
    CLK_PCKENR1 = 0xFF;
    TIM4_CR1 = 0x00;
    TIM4_PSCR = 7;
    TIM4_ARR = (unsigned char)(250u - 1u);
    TIM4_CNTR = 0x00;
    /* One UG so PSCR/ARR take effect; then clear the UIF it sets. */
    TIM4_EGR = TIM4_EGR_UG;
    TIM4_SR = 0x00;
    TIM4_CR1 = TIM4_CR1_CEN;
}

static void hold_select_low_2ms(void)
{
    /* Reset count without UG. Clear any stale UIF, then wait one
       overflow with the select already driven low. */
    TIM4_CNTR = 0x00;
    TIM4_SR = 0x00;
    while ((TIM4_SR & TIM4_SR_UIF) == 0u) {
        /* Select ODR bits stay low for this entire wait. */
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
    timer_init_2ms();

    heartbeat = 0u;
    for (;;) {
        for (slot = 0u; slot < SLOT_COUNT; slot++) {
            /* Blanking: all selects HIGH, load '164. */
            selects_off();
            shift_all_ones();
            /* Active: one select LOW, then hold 2 ms while low. */
            select_slot(slot);
            hold_select_low_2ms();
        }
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
