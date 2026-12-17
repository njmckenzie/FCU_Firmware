/* Segment / LED map from spare-board segment-finder walk
   (Nate, 2026-11-25), with LED8→LED9 correction.

   Digits identical: Q0=g Q1=f Q2=a Q3=b Q4=d Q5=dp Q6=e Q7=c
   LEDs: Q0=LED4 Q1=LED5 Q2=LED6 Q3=LED9(heat) Q4=LED7(cool)
         Q5=LED1+2+3  Q6/Q7 unused
   Fan speed silk (OEM Auto chase LED4→5→6 = High→Med→Low):
         LED4=High  LED5=Med  LED6=Low
         Ultra-low (FW477+): all three at ~1/4 luminance (mux duty)

   Physical: PC7 “digit 2” = LEFT (tens), PG0 “digit 1” = RIGHT (ones).

   Working polarity: SEGMENT_ACTIVE_LOW — OR SEG_* “on” bits, invert
   before '164 shift.

   Mux: TIM4 1 ms select hold (FW479). PE1 open-drain rise is 40 spins
   so a 3-slot frame is about 4 ms. Quarter luminance stays 1/4 of
   the LED slot.
*/

#ifndef DISPLAY_MAP_H
#define DISPLAY_MAP_H

#define SEG_UNKNOWN 0xFF

#define SEGMENT_ACTIVE_LOW 1

/* ---- Digit segments (both selects) ---- */
#define SEG_A_Q  2
#define SEG_B_Q  3
#define SEG_C_Q  7
#define SEG_D_Q  4
#define SEG_E_Q  6
#define SEG_F_Q  1
#define SEG_G_Q  0
#define SEG_DP_Q 5

#define SEG_A  (1u << SEG_A_Q)  /* 0x04 */
#define SEG_B  (1u << SEG_B_Q)  /* 0x08 */
#define SEG_C  (1u << SEG_C_Q)  /* 0x80 */
#define SEG_D  (1u << SEG_D_Q)  /* 0x10 */
#define SEG_E  (1u << SEG_E_Q)  /* 0x40 */
#define SEG_F  (1u << SEG_F_Q)  /* 0x02 */
#define SEG_G  (1u << SEG_G_Q)  /* 0x01 */
#define SEG_DP (1u << SEG_DP_Q) /* 0x20 */

/* ---- LED group ---- */
#define LED4_WHITE_Q    0
#define LED5_WHITE_Q    1
#define LED6_WHITE_Q    2
#define LED9_RED_HEAT_Q 3
#define LED7_BLUE_Q     4
#define LED1_BLUE_Q     5
#define LED2_BLUE_Q     5
#define LED3_BLUE_Q     5

#define LED4_WHITE    (1u << LED4_WHITE_Q)    /* 0x01 */
#define LED5_WHITE    (1u << LED5_WHITE_Q)    /* 0x02 */
#define LED6_WHITE    (1u << LED6_WHITE_Q)    /* 0x04 */
#define LED9_RED_HEAT (1u << LED9_RED_HEAT_Q) /* 0x08 heat */
#define LED7_BLUE     (1u << LED7_BLUE_Q)     /* 0x10 cool */
#define LED123_BLUE   (1u << LED1_BLUE_Q)     /* 0x20 */

#endif
