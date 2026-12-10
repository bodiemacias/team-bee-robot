#ifndef BOXSUBHSM_H
#define BOXSUBHSM_H

#include <stdint.h>
#include "ES_Configure.h"
#include "ES_Framework.h"

// Spin once with the center laser, then shoot the closest thing that is on the field.
// nearCenter: 1 = scanning at (or near) the center cross: tape early in an approach is the cross
// startShot: 1 = the start: only the beacon, shoot it from here, never drive
// Returns TARGET_DONE (param = balls fired, 0 = nothing on the field found).
uint8_t InitBoxSubHSM(uint8_t nearCenter, uint8_t startShot);
ES_Event RunBoxSubHSM(ES_Event ThisEvent);
int32_t Box_ShotHeading(void);  // heading of the box it fired at, x10
uint8_t Box_BeaconHeading(int32_t *heading);   // 1 = the last scan saw the beacon (heading x10 for the front to face it)

#endif
