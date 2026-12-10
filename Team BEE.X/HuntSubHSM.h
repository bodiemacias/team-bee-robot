#ifndef HUNTSUBHSM_H
#define HUNTSUBHSM_H

#include <stdint.h>
#include "ES_Configure.h"
#include "ES_Framework.h"

// Spin until the beacon, drive at it, shoot it up close (USE_OPP and HUNT_OPP in RobotHSM.c).
// nearCenter: 1 = starting at (or near) the center cross: tape early in the drive is the cross
// Returns TARGET_DONE (param = balls fired, 0 = not found or not reached).
uint8_t InitHuntSubHSM(uint8_t nearCenter);
ES_Event RunHuntSubHSM(ES_Event ThisEvent);
int32_t Hunt_ShotHeading(void);     // heading of the opponent when it fired, x10

#endif
