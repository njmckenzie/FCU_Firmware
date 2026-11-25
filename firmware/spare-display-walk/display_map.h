/* Segment / LED map from spare-board segment-finder walk.
   Nate: pressed M once (active-low), then all 24 steps
   (2026-11-25). Digit 1 and digit 2 share the same Q map.
   Full write-up: docs/segment-finder-map.md (Project store) and
   SEGMENT_MAP.md in this folder.

   Working polarity: SEGMENT_ACTIVE_LOW (post–one-M). Pattern for
   a lit Q is ~(1<<Q) when active-low; (1<<Q) when active-high.

   SLOT_HOLD_MS = select re-assert / button sample (OEM 2 ms).
*/

#ifndef DISPLAY_MAP_H
#define DISPLAY_MAP_H

#define SEG_UNKNOWN 0xFF

/* 1 = working polarity on this spare (after one M from old default). */
#define SEGMENT_ACTIVE_LOW 1

/* Select re-assert / button poll period while holding one lamp. */
#define SLOT_HOLD_MS 2

/* ---- Digit segments (both digit 1 and digit 2) ----
   Q0=g  Q1=f  Q2=a  Q3=b  Q4=d  Q5=dp  Q6=e  Q7=c
*/
#define SEG_A_Q  2
#define SEG_B_Q  3
#define SEG_C_Q  7
#define SEG_D_Q  4
#define SEG_E_Q  6
#define SEG_F_Q  1
#define SEG_G_Q  0
#define SEG_DP_Q 5

/* Bit masks: bit N = '164 QN (OR into a slot pattern). */
#define SEG_A  (1u << SEG_A_Q)  /* 0x04 */
#define SEG_B  (1u << SEG_B_Q)  /* 0x08 */
#define SEG_C  (1u << SEG_C_Q)  /* 0x80 */
#define SEG_D  (1u << SEG_D_Q)  /* 0x10 */
#define SEG_E  (1u << SEG_E_Q)  /* 0x40 */
#define SEG_F  (1u << SEG_F_Q)  /* 0x02 */
#define SEG_G  (1u << SEG_G_Q)  /* 0x01 */
#define SEG_DP (1u << SEG_DP_Q) /* 0x20 */

/* ---- LED group ----
   Q0=LED4  Q1=LED5  Q2=LED6  Q3=LED8  Q4=LED7
   Q5=LED1+LED2+LED3 together  Q6/Q7=nothing
   LED9 (red heat) not confirmed; Nate logged LED8 on Q3.
*/
#define LED4_WHITE_Q    0
#define LED5_WHITE_Q    1
#define LED6_WHITE_Q    2
#define LED8_Q          3
#define LED7_BLUE_Q     4
#define LED1_BLUE_Q     5 /* shared with LED2/LED3 */
#define LED2_BLUE_Q     5
#define LED3_BLUE_Q     5
#define LED9_RED_HEAT_Q SEG_UNKNOWN

#define LED4_WHITE (1u << LED4_WHITE_Q) /* 0x01 */
#define LED5_WHITE (1u << LED5_WHITE_Q) /* 0x02 */
#define LED6_WHITE (1u << LED6_WHITE_Q) /* 0x04 */
#define LED8       (1u << LED8_Q)       /* 0x08 */
#define LED7_BLUE  (1u << LED7_BLUE_Q)  /* 0x10 */
#define LED123_BLUE (1u << LED1_BLUE_Q) /* 0x20 — LED1+2+3 */

#endif
