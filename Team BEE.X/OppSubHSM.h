#ifndef OPPSUBHSM_H
#define OPPSUBHSM_H

#include <stdint.h>
#include "ES_Configure.h"
#include "ES_Framework.h"

// mode: START_FROM_SCAN (turn to heading first) or START_FROM_SIGHT (detector sees it now)
// Returns TARGET_DONE (param = balls fired) or TARGET_LOST.
uint8_t InitOppSubHSM(uint8_t mode, int32_t headingX10, uint8_t nBalls);
ES_Event RunOppSubHSM(ES_Event ThisEvent);

#endif
