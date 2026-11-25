/* Measured from Light Test.mp4 (Nate approved). Walk: one Q at a
   time, digit 1 → LED group → digit 2. Digits share Q0–Q6 for
   a–g. Digit 2 on Q7 lights segment c, not dp — measured quirk.

   LED group: each Q below is the alone-lit output. On Q0–Q3 the
   walk also co-lit the white/heat partner (LED4/5/6/7 with
   LED1/2/3/9). Recorded as observed; alone Q is the drive bit.

   Segment-finder mode steps Q0–Q7 inside each mux slot (24 steps)
   under button control. SLOT_HOLD_MS is the select re-assert /
   button sample period (OEM slot dwell, 2 ms).
*/

#ifndef DISPLAY_MAP_H
#define DISPLAY_MAP_H

#define SEG_UNKNOWN 0xFF

/* Select re-assert / button poll period while holding one lamp. */
#define SLOT_HOLD_MS 2

/* Digit 1 and digit 2 (Q0–Q6). Digit 1 dp is Q7; see note. */
#define SEG_A_Q  0
#define SEG_B_Q  1
#define SEG_C_Q  2
#define SEG_D_Q  3
#define SEG_E_Q  4
#define SEG_F_Q  5
#define SEG_G_Q  6
#define SEG_DP_Q 7

/* LED4/5/6 white speed; LED9 red heat. Alone Q listed; co-lit
   partners on Q0–Q3 noted below. */
#define LED1_BLUE_Q     0 /* Q0 also co-lit LED4 */
#define LED2_BLUE_Q     1 /* Q1 also co-lit LED5 */
#define LED3_BLUE_Q     2 /* Q2 also co-lit LED6 */
#define LED4_WHITE_Q    7 /* alone on Q7; also co-lit on Q0 */
#define LED5_WHITE_Q    6 /* alone on Q6; also co-lit on Q1 */
#define LED6_WHITE_Q    5 /* alone on Q5; also co-lit on Q2 */
#define LED7_BLUE_Q     4 /* alone on Q4; also co-lit on Q3 */
#define LED9_RED_HEAT_Q 3 /* Q3 also co-lit LED7 */

/* Digit 1 vs digit 2: agree on a–g (Q0–Q6). On Q7 digit 1 is
   dp, digit 2 is c (not dp). No separate digit-2 dp seen. */

#endif
