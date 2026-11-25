/* Spare-board Modbus RTU reads (build step 3 / FF-18).

   UART2 9600 8N1 on PD5 TX / PD6 RX; DE = PD4 (high = TX).
   Slave address default 15. FC 03 + 04 only; writes → exception 01.
   CRC-16 Modbus; ignore RX while transmitting (echo).
   Frame end ≈ 4 ms silence (~3.5 char times at 9600).

   Also: room/coil ADC → display (proven TIM4 mux + map) so the
   board shows life while probing with mbpoll.

   Exposes live input regs (temps/faults/ADC/debug) and readable
   holding stubs (defaults). Writes not implemented yet (step 4).

   Bench: Korad 12 V EC6; ST-LINK SWIM/GND/RST; no PROG1 +5 with
   Korad. Flash only with Nate OK. USB-RS485 to Modbus A/B.
*/

#include "stm8s105.h"
#include "display_map.h"
#include "therm_table.h"

#define FW_VERSION       104u   /* 1.04 — RX IRQ + HSE baud fix */
#define MB_SLAVE_ADDR    15u
#define MB_RX_MAX        64u
#define MB_TX_MAX        64u
#define MB_MAX_REGS      32u
#define MB_GAP_MS        4u     /* ≥ 3.5 char silence */

#define ADC_CH_ROOM  2u
#define ADC_CH_COIL  3u
#define ADC_AVG_SAMPLES  16u
#define SAMPLE_EVERY_MS  500u

#define FAULT_NONE  0
#define FAULT_ROOM  4
#define FAULT_COIL  5

#define SLOT_DIGIT_1   0
#define SLOT_LED_GROUP 1
#define SLOT_DIGIT_2   2

#define PE1_RISE_SPINS 200u

#define BIT_SET(reg, mask) \
    ((reg) = (unsigned char)((reg) | (unsigned char)(mask)))
#define BIT_CLR(reg, mask) \
    ((reg) = (unsigned char)((reg) & (unsigned char)~(unsigned char)(mask)))

/* ---- live sensor / display state ---- */

static unsigned char g_pat_d1;
static unsigned char g_pat_d2;
static unsigned char g_pat_led;
static unsigned char g_fault_room;
static unsigned char g_fault_coil;
static int           g_room_tf;   /* tenths °F */
static int           g_coil_tf;
static unsigned int  g_room_adc;
static unsigned int  g_coil_adc;
static unsigned int  g_minutes;
static unsigned int  g_ms_accum;
static unsigned int  g_mb_ok;
static unsigned int  g_mb_crc_err;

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

/* ---- Modbus RX/TX ---- */

static unsigned char g_rx[MB_RX_MAX];
static volatile unsigned char g_rx_len;
static volatile unsigned char g_gap_ms;
static volatile unsigned char g_txing;   /* discard RX echo while set */
static unsigned char g_clk_hse;         /* 1 = 11.0592 MHz crystal */

static void mb_tick_1ms(void);

/* ---- timing helpers ---- */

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

/* TIM4 ≈ 1 ms. HSE 11.0592 MHz: /64, ARR=172.
   HSI 16 MHz fallback: /128, ARR=124. UG once at init. */
static void timer_init_1ms(void)
{
    CLK_PCKENR1 = 0xFF;
    TIM4_CR1 = 0x00;
    if (g_clk_hse != 0u) {
        TIM4_PSCR = 6;   /* /64 */
        TIM4_ARR = 172u;
    } else {
        TIM4_PSCR = 7;   /* /128 */
        TIM4_ARR = (unsigned char)(125u - 1u);
    }
    TIM4_CNTR = 0x00;
    TIM4_EGR = TIM4_EGR_UG;
    TIM4_SR = 0x00;
    TIM4_CR1 = TIM4_CR1_CEN;
}

static void wait_1ms(void)
{
    TIM4_CNTR = 0x00;
    TIM4_SR = 0x00;
    while ((TIM4_SR & TIM4_SR_UIF) == 0u) {
    }
    TIM4_SR = 0x00;
    /* Advance Modbus inter-frame gap while display dwells. */
    mb_tick_1ms();
}

static void wait_ms(unsigned int ms)
{
    while (ms != 0u) {
        wait_1ms();
        ms--;
    }
}

/* ---- display drive (count-proven path) ---- */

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
        BIT_CLR(PG_ODR, 1u << 0);
    } else if (slot == SLOT_LED_GROUP) {
        BIT_SET(PC_CR1, 1u << 6);
        BIT_SET(PC_CR2, 1u << 6);
        BIT_SET(PC_DDR, 1u << 6);
        BIT_CLR(PC_ODR, 1u << 6);
    } else {
        BIT_SET(PC_CR1, 1u << 7);
        BIT_SET(PC_CR2, 1u << 7);
        BIT_SET(PC_DDR, 1u << 7);
        BIT_CLR(PC_ODR, 1u << 7);
    }
}

static void hold_select_low_2ms(void)
{
    /* wait_1ms advances Modbus gap; UART RX is interrupt-driven. */
    wait_1ms();
    wait_1ms();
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

/* ---- GPIO / clock ---- */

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

    /* PD0 clock, PD2 fan idle high, PD4 DE low (RX), PD5 TX */
    BIT_CLR(PD_ODR, (1u << 0) | (1u << 3) | (1u << 4) | (1u << 7));
    BIT_SET(PD_ODR, 1u << 2);
    BIT_SET(PD_CR1, (1u << 0) | (1u << 2) | (1u << 3) | (1u << 4) | (1u << 5) | (1u << 7));
    BIT_SET(PD_CR2, 1u << 0);
    BIT_SET(PD_DDR, (1u << 0) | (1u << 2) | (1u << 3) | (1u << 4) | (1u << 5) | (1u << 7));
    /* PD6 RX input with pull-up */
    BIT_CLR(PD_DDR, 1u << 6);
    BIT_SET(PD_CR1, 1u << 6);
    BIT_CLR(PD_CR2, 1u << 6);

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

/* Prefer 11.0592 MHz HSE (exact 9600). Fall back to HSI 16 MHz. */
static void clock_init(void)
{
    unsigned int guard;

    g_clk_hse = 0u;
    CLK_ICKR = (unsigned char)(CLK_ICKR | CLK_ICKR_HSIEN);
    CLK_ECKR = (unsigned char)(CLK_ECKR | CLK_ECKR_HSEEN);
    guard = 60000u;
    while ((CLK_ECKR & CLK_ECKR_HSERDY) == 0u) {
        if (guard == 0u) {
            break;
        }
        guard--;
    }

    CLK_CKDIVR = 0x00;
    if (guard != 0u) {
        CLK_SWR = CLK_SOURCE_HSE;
        CLK_SWCR = (unsigned char)(CLK_SWCR | CLK_SWCR_SWEN);
        guard = 60000u;
        while ((CLK_SWCR & CLK_SWCR_SWBSY) != 0u) {
            if (guard == 0u) {
                break;
            }
            guard--;
        }
        if (CLK_CMSR == CLK_SOURCE_HSE) {
            g_clk_hse = 1u;
        }
    }

    if (g_clk_hse == 0u) {
        CLK_SWR = CLK_SOURCE_HSI;
        CLK_SWCR = (unsigned char)(CLK_SWCR | CLK_SWCR_SWEN);
        CLK_ECKR = (unsigned char)(CLK_ECKR & (unsigned char)~CLK_ECKR_HSEEN);
    }

    CLK_PCKENR1 = 0xFF;
    CLK_PCKENR2 = (unsigned char)(CLK_PCKENR2 | CLK_PCKENR2_ADC);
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

/* ---- UART2 Modbus ---- */

/* HSE 11.0592 MHz / 9600 = 1152 = 0x0480 (exact).
   HSI fallback: 16 MHz / 9600 ≈ 1667 = 0x0683. */
static void uart2_init(void)
{
    BIT_SET(PD_DDR, 1u << 5);   /* TX out */
    BIT_SET(PD_CR1, 1u << 5);
    BIT_CLR(PD_DDR, 1u << 6);   /* RX in */
    BIT_SET(PD_CR1, 1u << 6);

    BIT_CLR(PD_ODR, 1u << 4);   /* DE idle RX */
    BIT_SET(PD_DDR, 1u << 4);
    BIT_SET(PD_CR1, 1u << 4);

    UART2_CR1 = 0x00;           /* 8N1 */
    UART2_CR3 = 0x00;
    if (g_clk_hse != 0u) {
        UART2_BRR2 = 0x00;
        UART2_BRR1 = 0x48;
    } else {
        UART2_BRR2 = 0x03;
        UART2_BRR1 = 0x68;
    }
    /* RXNE interrupt: STM8 UART is 1-deep; polling during 1 ms
       waits overran and dropped bytes → bad CRC → silent (no DE). */
    UART2_CR2 = (unsigned char)(UART2_CR2_TEN | UART2_CR2_REN | UART2_CR2_RIEN);
}

/* IRQ21: capture every RX byte (and clear OR by reading SR+DR). */
void uart2_rx_isr(void) __interrupt(UART2_RX_IRQ)
{
    unsigned char sr;
    unsigned char b;

    sr = UART2_SR;
    b = UART2_DR;

    if (g_txing != 0u) {
        return;
    }
    if ((sr & UART2_SR_RXNE) == 0u && (sr & UART2_SR_OR) == 0u) {
        return;
    }
    if (g_rx_len < MB_RX_MAX) {
        g_rx[g_rx_len] = b;
        g_rx_len++;
    }
    g_gap_ms = 0u;
}

static void de_tx(void)
{
    BIT_SET(PD_ODR, 1u << 4);
}

static void de_rx(void)
{
    BIT_CLR(PD_ODR, 1u << 4);
}

static unsigned int mb_crc16(const unsigned char *buf, unsigned char len)
{
    unsigned int crc;
    unsigned char i;

    crc = 0xFFFFu;
    while (len != 0u) {
        crc = (unsigned int)(crc ^ (unsigned int)(*buf));
        for (i = 0u; i < 8u; i++) {
            if ((crc & 1u) != 0u) {
                crc = (unsigned int)((crc >> 1) ^ 0xA001u);
            } else {
                crc = (unsigned int)(crc >> 1);
            }
        }
        buf++;
        len--;
    }
    return crc;
}

static void mb_tx(const unsigned char *buf, unsigned char len)
{
    unsigned char i;
    unsigned int guard;

    g_txing = 1u;
    de_tx();
    /* Short settle for transceiver. */
    spin_n(20u);

    for (i = 0u; i < len; i++) {
        guard = 20000u;
        while ((UART2_SR & UART2_SR_TXE) == 0u) {
            if (guard == 0u) {
                break;
            }
            guard--;
        }
        UART2_DR = buf[i];
    }

    guard = 20000u;
    while ((UART2_SR & UART2_SR_TC) == 0u) {
        if (guard == 0u) {
            break;
        }
        guard--;
    }

    de_rx();
    /* Flush any echo sitting in DR. */
    if ((UART2_SR & UART2_SR_RXNE) != 0u) {
        (void)UART2_DR;
    }
    g_txing = 0u;
}

static void mb_exception(unsigned char fc, unsigned char code)
{
    unsigned char tx[5];
    unsigned int crc;

    tx[0] = MB_SLAVE_ADDR;
    tx[1] = (unsigned char)(fc | 0x80u);
    tx[2] = code;
    crc = mb_crc16(tx, 3u);
    tx[3] = (unsigned char)(crc & 0xFFu);
    tx[4] = (unsigned char)(crc >> 8);
    mb_tx(tx, 5u);
}

/* Holding register value (FC03). Temps as tenths °F in holdings too
   for convenience where the map uses setpoints; live sensors are
   primarily on input regs. */
static unsigned int holding_get(unsigned int addr)
{
    switch (addr) {
    case 28301u: return 1u;           /* on */
    case 28302u: return 1u;           /* cool stub */
    case 28303u: return 6u;           /* auto stub */
    case 28306u:
    case 28307u: return 0u;
    case 28308u: return 86u;          /* °F upper */
    case 28309u: return 46u;
    case 28310u: return 780u;         /* cool SP 78.0 °F tenths */
    case 28311u: return 680u;
    case 28312u: return 780u;
    case 28313u: return 680u;
    case 28314u: return 0u;
    case 28315u: return 1u;
    case 28316u: return 1u;
    case 28317u: return 1u;
    case 28318u: return 0u;
    case 28319u: return 1u;           /* °F display */
    case 28320u: return 1u;
    case 28321u: return (unsigned int)MB_SLAVE_ADDR;
    case 28328u: return 0u;           /* room source = thermistor */
    case 28329u: return 50u;
    case 28405u: return 500u;
    case 28406u: return 1600u;
    case 28420u: return 1u;           /* Modbus temps in tenths °F */
    default:
        /* Readable stubs for other mapped holdings; unknown far
           addresses still exception 02. */
        if (addr >= 28301u && addr <= 28503u) {
            return 0u;
        }
        return 0xFFFFu;
    }
}

static unsigned int input_get(unsigned int addr)
{
    switch (addr) {
    case 46801u:
        return g_fault_room ? 32767u : (unsigned int)g_room_tf;
    case 46802u:
        return g_fault_coil ? 32767u : (unsigned int)g_coil_tf;
    case 46803u: return 0u;           /* fan off stub */
    case 46804u: return 0u;
    case 46805u: return 0u;
    case 46806u: return 0u;
    case 46807u: return 0u;
    case 46808u: return 0u;
    case 46809u: return g_fault_room ? 1u : 0u;
    case 46810u: return g_fault_coil ? 1u : 0u;
    case 46811u: return 0u;
    case 46812u: return 32767u;
    case 46813u: return 1u;           /* DHT not fitted */
    case 46814u: return 0u;
    case 46815u: return 0u;
    case 46816u: return 32767u;
    case 46901u: return (unsigned int)FW_VERSION;
    case 46902u: return g_minutes;
    case 46903u: return (unsigned int)g_clk_hse; /* 1 = HSE 11.0592 */
    case 46904u: return 0u;
    case 46905u: return g_room_adc;
    case 46906u: return g_coil_adc;
    case 46915u: return g_mb_ok;
    case 46916u: return g_mb_crc_err;
    case 46917u: return 0u;
    default:
        return 0xFFFFu;
    }
}

static void mb_reply_regs(unsigned char fc, unsigned int start,
                          unsigned int qty)
{
    unsigned char tx[MB_TX_MAX];
    unsigned char i;
    unsigned int v;
    unsigned int crc;
    unsigned char n;

    if (qty == 0u || qty > MB_MAX_REGS) {
        mb_exception(fc, 3u);
        return;
    }

    n = (unsigned char)(qty * 2u);
    if ((unsigned int)n + 5u > MB_TX_MAX) {
        mb_exception(fc, 3u);
        return;
    }

    tx[0] = MB_SLAVE_ADDR;
    tx[1] = fc;
    tx[2] = n;

    for (i = 0u; i < qty; i++) {
        if (fc == 3u) {
            v = holding_get((unsigned int)(start + i));
        } else {
            v = input_get((unsigned int)(start + i));
        }
        if (v == 0xFFFFu) {
            mb_exception(fc, 2u);
            return;
        }
        tx[(unsigned char)(3u + i * 2u)] = (unsigned char)(v >> 8);
        tx[(unsigned char)(4u + i * 2u)] = (unsigned char)(v & 0xFFu);
    }

    crc = mb_crc16(tx, (unsigned char)(3u + n));
    tx[(unsigned char)(3u + n)] = (unsigned char)(crc & 0xFFu);
    tx[(unsigned char)(4u + n)] = (unsigned char)(crc >> 8);
    mb_tx(tx, (unsigned char)(5u + n));
    g_mb_ok++;
}

static void mb_handle_frame(const unsigned char *frame, unsigned char len)
{
    unsigned int crc_rx;
    unsigned int crc_calc;
    unsigned char fc;
    unsigned int start;
    unsigned int qty;

    if (len < 4u) {
        return;
    }
    if (frame[0] != MB_SLAVE_ADDR) {
        return;
    }

    crc_rx = (unsigned int)frame[len - 2u]
           | ((unsigned int)frame[len - 1u] << 8);
    crc_calc = mb_crc16(frame, (unsigned char)(len - 2u));
    if (crc_rx != crc_calc) {
        g_mb_crc_err++;
        return;
    }

    fc = frame[1];
    if (fc == 3u || fc == 4u) {
        if (len != 8u) {
            mb_exception(fc, 3u);
            return;
        }
        start = ((unsigned int)frame[2] << 8) | (unsigned int)frame[3];
        qty = ((unsigned int)frame[4] << 8) | (unsigned int)frame[5];
        mb_reply_regs(fc, start, qty);
        return;
    }

    /* Reads-only step: reject writes. */
    mb_exception(fc, 1u);
}

static void mb_tick_1ms(void)
{
    unsigned char frame[MB_RX_MAX];
    unsigned char len;
    unsigned char i;

    if (g_rx_len == 0u) {
        return;
    }
    if (g_gap_ms < 255u) {
        g_gap_ms++;
    }
    if (g_gap_ms < MB_GAP_MS) {
        return;
    }

    /* Snapshot under sim; reply with IRQs on so TX waits stay responsive. */
    __asm__("sim");
    len = g_rx_len;
    if (len > MB_RX_MAX) {
        len = MB_RX_MAX;
    }
    for (i = 0u; i < len; i++) {
        frame[i] = g_rx[i];
    }
    g_rx_len = 0u;
    g_gap_ms = 0u;
    __asm__("rim");

    mb_handle_frame(frame, len);
}

/* ---- ADC / therm ---- */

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

static void refresh_patterns(void)
{
    int tf;
    unsigned char fault;
    unsigned char whole;
    unsigned char tens;
    unsigned char ones;
    int rounded;

    /* Show room °F; LED123 = room. Faults P4/P5. */
    tf = g_room_tf;
    fault = g_fault_room;
    g_pat_led = LED123_BLUE;

    if (fault != 0u) {
        g_pat_d2 = FONT_P;
        g_pat_d1 = digit_pattern(fault);
        return;
    }
    if (g_fault_coil != 0u && g_fault_room == 0u) {
        /* Prefer showing room; coil fault only via Modbus unless room OK
           and we want coil fault visible — keep room on digits. */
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

static void sample_sensors(void)
{
    unsigned int adc;
    int tf;

    adc = adc_average(ADC_CH_ROOM);
    g_room_adc = adc;
    if (therm_lookup(THERM_ROOM, adc, &tf)) {
        g_room_tf = tf;
        g_fault_room = 0u;
    } else {
        g_fault_room = FAULT_ROOM;
        g_room_tf = 0;
    }

    adc = adc_average(ADC_CH_COIL);
    g_coil_adc = adc;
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
    unsigned int since_sample;

    outputs_safe();
    clock_init();
    timer_init_1ms();
    uart2_init();
    adc_init();
    __asm__("rim");   /* enable UART2 RX IRQ */

    selects_off();
    shift_msb_first(0x00u);
    selects_off();

    g_fault_room = FAULT_ROOM;
    g_fault_coil = FAULT_COIL;
    g_room_tf = 0;
    g_coil_tf = 0;
    g_pat_d2 = FONT_DASH;
    g_pat_d1 = FONT_DASH;
    g_pat_led = LED123_BLUE;
    g_rx_len = 0u;
    g_gap_ms = 0u;
    g_txing = 0u;
    g_minutes = 0u;
    g_ms_accum = 0u;
    g_mb_ok = 0u;
    g_mb_crc_err = 0u;

    sample_sensors();
    since_sample = 0u;

    for (;;) {
        BIT_SET(PB_ODR, 1u << 7);
        /* Display frame: 3 × 2 ms holds; Modbus polled inside holds. */
        refresh_display();
        BIT_CLR(PB_ODR, 1u << 7);

        g_ms_accum = (unsigned int)(g_ms_accum + 6u);
        since_sample = (unsigned int)(since_sample + 6u);

        if (since_sample >= SAMPLE_EVERY_MS) {
            since_sample = 0u;
            sample_sensors();
        }

        if (g_ms_accum >= 60000u) {
            g_ms_accum = 0u;
            if (g_minutes < 65535u) {
                g_minutes++;
            }
        }
    }
}
