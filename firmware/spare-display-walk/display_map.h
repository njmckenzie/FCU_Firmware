/* Unmeasured. Nothing in this file was taken from the original
   firmware or from a continuity check.

   The walk does not read the names below. It always steps Q0
   through Q7 and shows each one on digit 1, then the LED group,
   then digit 2. After the walk, write the output number you saw
   (0 through 7). Leave 0xFF for anything you did not see.

   Digit 1 and digit 2 share these segment outputs. The select
   line picks the digit. If the two digits ever disagree for the
   same Q, leave the define at 0xFF and write the difference in
   the note at the bottom.

   SLOT_DWELL_MS is how long each lamp stays on. It is a pause
   chosen so a person can write, not a time measured on the unit.
   The original display moves every 2 ms. On the 11.0592 MHz
   crystal this timer cannot make an exact millisecond: 1000 here
   is about 0.995 s. The arithmetic is in timer_start() in main.c.

   CYCLE_GAP_MS is a dark pause before Q0, so the start of the
   cycle is obvious. Same unmeasured timer. Set it to 0 for no
   pause. 2000 is about 1.99 s.
*/

#ifndef DISPLAY_MAP_H
#define DISPLAY_MAP_H

#define SEG_UNKNOWN 0xFF

#define SLOT_DWELL_MS 1000
#define CYCLE_GAP_MS  2000

#define SEG_A_Q  SEG_UNKNOWN
#define SEG_B_Q  SEG_UNKNOWN
#define SEG_C_Q  SEG_UNKNOWN
#define SEG_D_Q  SEG_UNKNOWN
#define SEG_E_Q  SEG_UNKNOWN
#define SEG_F_Q  SEG_UNKNOWN
#define SEG_G_Q  SEG_UNKNOWN
#define SEG_DP_Q SEG_UNKNOWN

/* LED4, LED5, and LED6 are the white speed lamps. Record the
   number printed on the board. LED9 is the red heat lamp. */
#define LED1_BLUE_Q     SEG_UNKNOWN
#define LED2_BLUE_Q     SEG_UNKNOWN
#define LED3_BLUE_Q     SEG_UNKNOWN
#define LED4_WHITE_Q    SEG_UNKNOWN
#define LED5_WHITE_Q    SEG_UNKNOWN
#define LED6_WHITE_Q    SEG_UNKNOWN
#define LED7_BLUE_Q     SEG_UNKNOWN
#define LED9_RED_HEAT_Q SEG_UNKNOWN

/* Note if digit 1 and digit 2 disagree:

*/

#endif
