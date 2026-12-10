// Motion.h - gyro turns and stuck checks.
// Headings are in TENTHS of a degree (900 = 90.0 deg), right turn = positive.
#ifndef MOTION_H
#define MOTION_H

#include <stdint.h>

#define DEG(d)  ((int32_t)(d) * 10)     // degrees -> heading units

// Turns. TURN_DONE is posted to RobotHSM when finished (param 1 = gave up, stuck).
// A turn that stops moving backs up a little and tries again by itself.
void    Turn_By(int16_t deg);                    // relative, normal speed (slows near the end)
void    Turn_BySpeed(int16_t deg, int8_t speed); // relative, constant speed (scans)
void    Turn_To(int32_t headingX10);             // absolute heading, short way around
void    Turn_Cancel(void);                       // stop now, no TURN_DONE
uint8_t CheckTurn(void);                         // event checker (in EVENT_CHECK_LIST)

int32_t Heading(void);                           // current heading x10

// Stuck check while driving forward: the laser readings should keep changing
void    Progress_Reset(void);                    // call when starting to drive forward
void    Progress_ResetFar(void);                 // same, off the tape: far walls count too (blind right corner)
uint8_t Progress_Stuck(void);                    // call every tick while driving: 1 = not moving

// Start cross: driving out at the start of the match ignores all tape for a while
void    CrossIgnore_Start(void);                 // call when starting to drive out
void    CrossIgnore_Pause(void);                 // call when driving out stops (an evade keeps the rest)
uint8_t CrossIgnore_Active(void);

#endif