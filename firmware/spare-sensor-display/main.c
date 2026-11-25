/* Spare-board room + coil temperature display (FF-16).

   ADC averages on PB2 (AIN2 / room) and PB3 (AIN3 / coil).
   Shows rounded whole °F on two digits.
   Alternates room ↔ coil every ~3 s; Fan button forces switch.
     Room view: LED1+2+3 marker (Q5)
     Coil view: LED9 heat (Q3)
   Faults: P4 room, P5 coil.

   Digit positions: Digit 2 LEFT (PC7) = tens;
                    Digit 1 RIGHT (PG0) = ones.

   Drive = spare-count-test proven mux (not the #15/#17 path):
     blank → short OD settle shift → select low → TIM4 2 ms hold
     Continuous digit1 → LED → digit2. TIM4 UG only at init.
     SEGMENT_ACTIVE_LOW: invert glyph “on” bits before shift.

   Bench (spare only): Korad 12 V EC6; ST-LINK SWIM/GND/RST;
   PROG1 +5 disconnected. No flash without Nate OK.
*/

#include "stm8s105.h"
#include "display_map.h"
#include "therm_table.h"

#define ROOM_PULLUP_KOHM_X10  THERM_ROOM_PULLUP_KOHM_X10
#define COIL_PULLUP_KOHM_X10  THERM_COIL_PULLUP_KOHM_X10

#define ADC_CH_ROOM  2u
#define ADC_CH_COIL  3u
#define ADC_AVG_SAMPLES  16u

/* View hold ≈ 3 s of TIM4 slot time (1500 × 2 ms). */
#define VIEW_HOLD_SLOTS  1500u
/* Resample ≈ every 0.5 s (250 × 2 ms). */
#define SAMPLE_EVERY_SLOTS  250u

#define FAULT_NONE  0
#define FAULT_ROOM  4
#define FAULT_COIL  5

#define VIEW_ROOM  0
#define VIEW_COIL  1

#define SLOT_DIGIT_1   0
#define SLOT_LED_GROUP 1
#define SLOT_DIGIT_2   2

#define PE1_RISE_SPINS 200u

#define BIT_SET(reg, mask) \
    ((reg) = (unsigned char)((reg) | (unsigned char)(mask)))
#define BIT_CLR(reg, mask) \
    ((reg) = (unsigned char)((reg) & (unsigned char)~(unsigned char)(mask)))

typedef char pullup_room_ok[(ROOM_PULLUP_KOHM_X10 == THERM_ROOM_PULLUP_KOHM_X10) ? 1 : -1];
typedef char pullup_coil_ok[(COIL_PULLUP_KOHM_X10 == THERM_COIL_PULLUP_KOHM_X10) ? 1 : -1];

static const unsigned char DIGIT_FONT[10] = {
    (unsigned char)(SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F),
    (unsigned char)(SEG_B | SEG_C),
    (unsigned char)(SEG_A | SEG_B | SEG_D | SEG_E | SEG_G),
    (unsigned char)(SEG_A | SEG_B | SEG_C | SEG_D | SEG_G),
    (unsigned char)(SEG_B | SEG_C | SEG_F | SEG_G),
    (unsigned char)(SEG_A | SEG_C | SEG_D | SEG_F | SEG_G),
    (unsigned char)(SEG_A | SEG_C | SEG_D | SEG_E | SEG_F | SEG_G),
    (unsigned char)(SEG_A | SEG_B | SEG_C),
    (unsigned char)(SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F | SEG_G),
    (unsigned char)(SEG_A | SEG_B | SEG_C | SEG_D | SEG_F | SEG_G)
};

#define FONT_P     (unsigned char)(SEG_A | SEG_B | SEG_E | SEG_F | SEG_G)
#define FONT_BLANK 0u
#define FONT_DASH  (unsigned char)(SEG_G)

static unsigned char g_pat_d1; /* PG0 right = ones */
static unsigned char g_pat_d2; /* PC7 left  = tens */
static unsigned char g_pat_led;

static unsigned char g_view;
static unsigned int  g_view_slots;
static unsigned char g_fault_room;
static unsigned char g_fault_coil;
static int           g_room_tf;
static int           g_coil_tf;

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
        BIT_CLR(PG_ODR, 1u << 0); /* Digit 1 RIGHT */
    } else if (slot == SLOT_LED_GROUP) {
        BIT_SET(PC_CR1, 1u << 6);
        BIT_SET(PC_CR2, 1u << 6);
        BIT_SET(PC_DDR, 1u << 6);
        BIT_CLR(PC_ODR, 1u << 6);
    } else {
        BIT_SET(PC_CR1, 1u << 7);
        BIT_SET(PC_CR2, 1u << 7);
        BIT_SET(PC_DDR, 1u << 7);
        BIT_CLR(PC_ODR, 1u << 7); /* Digit 2 LEFT */
    }
}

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

static void refresh_display(void)
{
    refresh_slot(g_pat_d1, SLOT_DIGIT_1);
    refresh_slot(g_pat_led, SLOT_LED_GROUP);
    refresh_slot(g_pat_d2, SLOT_DIGIT_2);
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

static void buttons_init(void)
{
    BIT_CLR(PE_DDR, 1u << 5);
    BIT_SET(PE_CR1, 1u << 5);
    BIT_CLR(PE_CR2, 1u << 5);

    BIT_CLR(PC_DDR, (1u << 1) | (1u << 2) | (1u << 3) | (1u << 5));
    BIT_SET(PC_CR1, (1u << 1) | (1u << 2) | (1u << 3) | (1u << 5));
    BIT_CLR(PC_CR2, (1u << 1) | (1u << 2) | (1u << 3) | (1u << 5));
}

static unsigned char fan_pressed(void)
{
    return (PC_IDR & (1u << 1)) == 0u ? 1u : 0u;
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
    CLK_PCKENR2 = (unsigned char)(CLK_PCKENR2 | CLK_PCKENR2_ADC);
}

static void adc_pins_analog(void)
{
    BIT_CLR(PB_DDR, (1u << 2) | (1u << 3));
    BIT_CLR(PB_CR1, (1u << 2) | (1u << 3));
    BIT_CLR(PB_CR2, (1u << 2) | (1u << 3));
}

static void adc_init(void)
{
    adc_pins_analog();
    ADC_CR1 = 0x00;
    ADC_CR2 = ADC_CR2_ALIGN;
    ADC_CR3 = 0x00;
    ADC_TDRL = (unsigned char)((1u << 2) | (1u << 3));
    ADC_TDRH = 0x00;
    ADC_CR1 = ADC_CR1_ADON;
    spin_n(50u);
}

static unsigned int adc_read_once(unsigned char channel)
{
    unsigned int v;
    unsigned int guard;

    ADC_CSR = (unsigned char)(channel & 0x0Fu);
    ADC_CR1 = (unsigned char)(ADC_CR1 | ADC_CR1_ADON);

    guard = 20000u;
    while ((ADC_CSR & ADC_CSR_EOC) == 0u) {
        if (guard == 0u) {
            return 0u;
        }
        guard--;
    }

    v = (unsigned int)ADC_DRH;
    v = (unsigned int)((v << 8) | (unsigned int)ADC_DRL);
    return v & 0x03FFu;
}

static unsigned int adc_average(unsigned char channel)
{
    unsigned int sum;
    unsigned char i;

    sum = 0u;
    for (i = 0u; i < ADC_AVG_SAMPLES; i++) {
        sum = (unsigned int)(sum + adc_read_once(channel));
    }
    return (unsigned int)(sum / ADC_AVG_SAMPLES);
}

static unsigned char therm_lookup(const therm_point_t *table, unsigned int adc,
                                  int *out_tf)
{
    unsigned char i;
    unsigned int a0;
    unsigned int a1;
    int t0;
    int t1;
    long num;
    long den;

    if (adc > table[0].adc || adc < table[THERM_TABLE_LEN - 1].adc) {
        return 0u;
    }
    if (adc == table[0].adc) {
        *out_tf = table[0].tenths_f;
        return 1u;
    }
    if (adc == table[THERM_TABLE_LEN - 1].adc) {
        *out_tf = table[THERM_TABLE_LEN - 1].tenths_f;
        return 1u;
    }

    for (i = 0u; i < (unsigned char)(THERM_TABLE_LEN - 1); i++) {
        a0 = table[i].adc;
        a1 = table[i + 1].adc;
        if (adc <= a0 && adc >= a1) {
            t0 = table[i].tenths_f;
            t1 = table[i + 1].tenths_f;
            if (a0 == a1) {
                *out_tf = t0;
                return 1u;
            }
            num = (long)(a0 - adc) * (long)(t1 - t0);
            den = (long)(a0 - a1);
            *out_tf = (int)(t0 + (int)((num + den / 2L) / den));
            return 1u;
        }
    }
    return 0u;
}

static unsigned char digit_pattern(unsigned char d)
{
    if (d > 9u) {
        return FONT_BLANK;
    }
    return DIGIT_FONT[d];
}

/* Left = tens (d2/PC7), right = ones (d1/PG0). */
static void refresh_patterns(void)
{
    int tf;
    unsigned char fault;
    unsigned char whole;
    unsigned char tens;
    unsigned char ones;
    int rounded;

    if (g_view == VIEW_ROOM) {
        tf = g_room_tf;
        fault = g_fault_room;
        g_pat_led = LED123_BLUE; /* room marker */
    } else {
        tf = g_coil_tf;
        fault = g_fault_coil;
        g_pat_led = LED9_RED_HEAT; /* coil marker */
    }

    if (fault != 0u) {
        /* "P4"/"P5": P on left (digit 2), digit on right (digit 1). */
        g_pat_d2 = FONT_P;
        g_pat_d1 = digit_pattern(fault);
        return;
    }

    if (tf < 0) {
        g_pat_d2 = FONT_DASH;
        g_pat_d1 = FONT_DASH;
        return;
    }

    rounded = (tf + 5) / 10;
    if (rounded > 99) {
        g_pat_d2 = FONT_DASH;
        g_pat_d1 = FONT_DASH;
        return;
    }
    whole = (unsigned char)rounded;
    tens = (unsigned char)(whole / 10u);
    ones = (unsigned char)(whole % 10u);
    g_pat_d2 = (tens == 0u) ? FONT_BLANK : digit_pattern(tens);
    g_pat_d1 = digit_pattern(ones);
}

static void set_view(unsigned char view)
{
    g_view = view;
    g_view_slots = VIEW_HOLD_SLOTS;
    refresh_patterns();
}

static void sample_sensors(void)
{
    unsigned int adc;
    int tf;

    adc = adc_average(ADC_CH_ROOM);
    if (therm_lookup(THERM_ROOM, adc, &tf)) {
        g_room_tf = tf;
        g_fault_room = 0u;
    } else {
        g_fault_room = FAULT_ROOM;
        g_room_tf = 0;
    }

    adc = adc_average(ADC_CH_COIL);
    if (therm_lookup(THERM_COIL, adc, &tf)) {
        g_coil_tf = tf;
        g_fault_coil = 0u;
    } else {
        g_fault_coil = FAULT_COIL;
        g_coil_tf = 0;
    }

    refresh_patterns();
}

void main(void)
{
    unsigned char fan_prev;
    unsigned char fan_now;
    unsigned int since_sample;
    unsigned int slot_ticks;

    (void)sizeof(pullup_room_ok);
    (void)sizeof(pullup_coil_ok);

    outputs_safe();
    clock_hsi_16mhz();
    timer_init_2ms();
    buttons_init();
    adc_init();

    selects_off();
    shift_msb_first(0x00u);
    selects_off();

    g_view = VIEW_ROOM;
    g_view_slots = VIEW_HOLD_SLOTS;
    g_fault_room = FAULT_ROOM;
    g_fault_coil = FAULT_COIL;
    g_room_tf = 0;
    g_coil_tf = 0;
    g_pat_d2 = FONT_DASH;
    g_pat_d1 = FONT_DASH;
    g_pat_led = LED123_BLUE;

    sample_sensors();
    fan_prev = fan_pressed();
    since_sample = 0u;
    slot_ticks = 0u;

    for (;;) {
        BIT_SET(PB_ODR, 1u << 7);
        refresh_display(); /* 3 × 2 ms slots; mux never pauses */
        BIT_CLR(PB_ODR, 1u << 7);

        slot_ticks = (unsigned int)(slot_ticks + 3u);
        since_sample = (unsigned int)(since_sample + 3u);

        if (g_view_slots > 3u) {
            g_view_slots = (unsigned int)(g_view_slots - 3u);
        } else {
            set_view(g_view == VIEW_ROOM ? VIEW_COIL : VIEW_ROOM);
        }

        fan_now = fan_pressed();
        if (fan_now != 0u && fan_prev == 0u) {
            set_view(g_view == VIEW_ROOM ? VIEW_COIL : VIEW_ROOM);
        }
        fan_prev = fan_now;

        if (since_sample >= SAMPLE_EVERY_SLOTS) {
            since_sample = 0u;
            sample_sensors();
        }

        (void)slot_ticks;
        spin_n(1u);
    }
}
