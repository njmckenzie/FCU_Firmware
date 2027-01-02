/* Plain STM8S105 register file for the spare-board display walk.
   Addresses are the bytes in the datasheet register map.
   This is not the ST peripheral library. */

#ifndef STM8S105_H
#define STM8S105_H

#define REG(addr) (*(volatile unsigned char *)(addr))

/* Port registers. ODR is the output latch, DDR is direction
   (1 = output), CR1 is push-pull when the pin is an output
   (1 = push-pull, 0 = open-drain). CR2 = 1 selects the
   faster output slope on a push-pull pin. */
#define PA_ODR REG(0x5000)
#define PA_IDR REG(0x5001)
#define PA_DDR REG(0x5002)
#define PA_CR1 REG(0x5003)
#define PA_CR2 REG(0x5004)

#define PB_ODR REG(0x5005)
#define PB_IDR REG(0x5006)
#define PB_DDR REG(0x5007)
#define PB_CR1 REG(0x5008)
#define PB_CR2 REG(0x5009)

#define PC_ODR REG(0x500A)
#define PC_IDR REG(0x500B)
#define PC_DDR REG(0x500C)
#define PC_CR1 REG(0x500D)
#define PC_CR2 REG(0x500E)

#define PD_ODR REG(0x500F)
#define PD_IDR REG(0x5010)
#define PD_DDR REG(0x5011)
#define PD_CR1 REG(0x5012)
#define PD_CR2 REG(0x5013)

#define PE_ODR REG(0x5014)
#define PE_IDR REG(0x5015)
#define PE_DDR REG(0x5016)
#define PE_CR1 REG(0x5017)
#define PE_CR2 REG(0x5018)

#define PG_ODR REG(0x501E)
#define PG_IDR REG(0x501F)
#define PG_DDR REG(0x5020)
#define PG_CR1 REG(0x5021)
#define PG_CR2 REG(0x5022)

/* Clock. HSE is the 11.0592 MHz crystal. HSI is the 16 MHz RC. */
#define CLK_ICKR    REG(0x50C0)
#define CLK_ECKR    REG(0x50C1)
#define CLK_CMSR    REG(0x50C3)
#define CLK_SWR     REG(0x50C4)
#define CLK_SWCR    REG(0x50C5)
#define CLK_CKDIVR  REG(0x50C6)
#define CLK_PCKENR1 REG(0x50C7)

#define CLK_ICKR_HSIEN  0x01
#define CLK_ICKR_HSIRDY 0x02
#define CLK_ECKR_HSEEN  0x01
#define CLK_ECKR_HSERDY 0x02
#define CLK_SOURCE_HSI  0xE1
#define CLK_SOURCE_HSE  0xB4
#define CLK_SWCR_SWBSY  0x01
#define CLK_SWCR_SWEN   0x02
#define CLK_SWCR_SWIF   0x08
#define CLK_PCKENR1_TIM4 0x10

/* Option / config: disable SWIM so PD1 (package pin 38) is GPIO. */
#define CFG_GCR     REG(0x7F60)
#define CFG_GCR_SWD 0x01  /* 1 = SWIM off, pin usable as I/O */

/* Reset status. Flags clear when software writes 1. */
#define RST_SR      REG(0x50B3)
#define RST_SR_IWDGF 0x02u

/* Independent watchdog. Clocked by LSI, so it keeps running if the CPU clock stops. */
#define IWDG_KR     REG(0x50E0)
#define IWDG_PR     REG(0x50E1)
#define IWDG_RLR    REG(0x50E2)
#define IWDG_KEY_ENABLE  0xCCu
#define IWDG_KEY_REFRESH 0xAAu
#define IWDG_KEY_ACCESS  0x55u
#define IWDG_PR_DIV256   0x06u

/* Beeper. Reset leaves it off. Writing 0 keeps it off. */
#define BEEP_CSR REG(0x50F3)

/* I2C would claim PE1 (display data) and PE2 (fan tach). */
#define I2C_CR1 REG(0x5210)

/* Timer output-enable registers. Clearing them leaves the pins
   as ordinary GPIO. TIM4 has no pin of its own. */
#define TIM1_CCER1 REG(0x525C)
#define TIM1_CCER2 REG(0x525D)
#define TIM1_BKR   REG(0x526D)
/* TIM2 (STM8S105 medium-density map). Do NOT use STM8S003/LD offsets —
   those put CNTR at 0x530C; on S105 that is PSCR, so the counter looks
   stuck and DHT wait loops hang forever (Modbus dies after ~2 s). */
#define TIM2_CR1   REG(0x5300)
#define TIM2_IER   REG(0x5301)
#define TIM2_SR1   REG(0x5302)
#define TIM2_SR2   REG(0x5303)
#define TIM2_EGR   REG(0x5304)
#define TIM2_CCMR1 REG(0x5305)
#define TIM2_CCMR2 REG(0x5306)
#define TIM2_CCMR3 REG(0x5307)
#define TIM2_CCER1 REG(0x5308)
#define TIM2_CCER2 REG(0x5309)
#define TIM2_CNTRH REG(0x530A)
#define TIM2_CNTRL REG(0x530B)
#define TIM2_PSCR  REG(0x530C)
#define TIM2_ARRH  REG(0x530D)
#define TIM2_ARRL  REG(0x530E)

#define TIM2_CR1_CEN 0x01
#define TIM2_EGR_UG  0x01

/* TIM3: fan PWM on CH1 (PD2). */
#define TIM3_CR1   REG(0x5320)
#define TIM3_IER   REG(0x5321)
#define TIM3_SR1   REG(0x5322)
#define TIM3_EGR   REG(0x5324)
#define TIM3_CCMR1 REG(0x5325)
#define TIM3_CCER1 REG(0x5327)
#define TIM3_CNTRH REG(0x5328)
#define TIM3_CNTRL REG(0x5329)
#define TIM3_PSCR  REG(0x532A)
#define TIM3_ARRH  REG(0x532B)
#define TIM3_ARRL  REG(0x532C)
#define TIM3_CCR1H REG(0x532D)
#define TIM3_CCR1L REG(0x532E)

#define TIM3_CR1_CEN   0x01
#define TIM3_CR1_ARPE  0x80
#define TIM3_EGR_UG    0x01
#define TIM3_CCER_CC1E 0x01
#define TIM3_CCER_CC1P 0x02  /* 1 = active low */

/* EXTI: Port E sensitivity in CR2 bits 1:0. */
#define EXTI_CR1 REG(0x50A0)
#define EXTI_CR2 REG(0x50A1)

#define TIM4_CR1  REG(0x5340)
#define TIM4_SR   REG(0x5342)
#define TIM4_EGR  REG(0x5343)
#define TIM4_CNTR REG(0x5344)
#define TIM4_PSCR REG(0x5345)
#define TIM4_ARR  REG(0x5346)

#define TIM4_CR1_CEN 0x01
#define TIM4_SR_UIF  0x01
#define TIM4_EGR_UG  0x01

/* ADC1 (10-bit). Right-align: result = (DRH << 8) | DRL. */
#define ADC_CSR  REG(0x5400)
#define ADC_CR1  REG(0x5401)
#define ADC_CR2  REG(0x5402)
#define ADC_CR3  REG(0x5403)
#define ADC_DRH  REG(0x5404)
#define ADC_DRL  REG(0x5405)
#define ADC_TDRH REG(0x5406)
#define ADC_TDRL REG(0x5407)

#define ADC_CSR_EOC   0x80
#define ADC_CR1_ADON  0x01
#define ADC_CR2_ALIGN 0x08  /* 1 = right alignment */

#define CLK_PCKENR2     REG(0x50C8)
#define CLK_PCKENR2_ADC 0x08

/* UART2 (PD5 TX, PD6 RX). */
#define UART2_SR   REG(0x5240)
#define UART2_DR   REG(0x5241)
#define UART2_BRR1 REG(0x5242)
#define UART2_BRR2 REG(0x5243)
#define UART2_CR1  REG(0x5244)
#define UART2_CR2  REG(0x5245)
#define UART2_CR3  REG(0x5246)

#define UART2_SR_RXNE 0x20
#define UART2_SR_OR   0x08
#define UART2_SR_TXE  0x80
#define UART2_SR_TC   0x40
#define UART2_CR2_REN  0x04
#define UART2_CR2_TEN  0x08
#define UART2_CR2_RIEN 0x20

#define CLK_PCKENR1_UART2 0x08

/* IRQ21 = UART2 RXNE/OR (STM8S105). */
#define UART2_RX_IRQ 21
/* IRQ4 = EXTI Port B (DHT22 data on PB0 / pin 21). */
#define PORTB_IRQ 4
/* IRQ6 = EXTI Port D (DHT22 data on PD1 / pin 38 when selected). */
#define PORTD_IRQ 6
/* IRQ7 = EXTI Port E (tach on PE2; filter PE1 in ISR). */
#define PORTE_IRQ 7

/* EXTI_CR1 Port B sensitivity bits 3:2 — both edges. */
#define EXTI_CR1_P1IS_MASK 0x0Cu
#define EXTI_CR1_P1IS_BOTH 0x0Cu
/* EXTI_CR1 Port D sensitivity bits 7:6 — both edges. */
#define EXTI_CR1_P3IS_MASK 0xC0u
#define EXTI_CR1_P3IS_BOTH 0xC0u

#endif
