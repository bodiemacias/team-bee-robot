#ifndef TOWERSUBHSM_H
#define TOWERSUBHSM_H

#include <stdint.h>
#include "ES_Configure.h"
#include "ES_Framework.h"

// mode: START_FROM_SCAN (turn to heading, then approach), START_FROM_SIGHT (beacon in
// view now, approach), START_AT_TAPE (already at the tape facing the tower).
// Returns TARGET_DONE (param = balls fired) or TARGET_LOST.
uint8_t InitTowerSubHSM(uint8_t mode, int32_t headingX10);
ES_Event RunTowerSubHSM(ES_Event ThisEvent);

#endif
