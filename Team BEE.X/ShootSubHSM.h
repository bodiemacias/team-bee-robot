#ifndef SHOOTSUBHSM_H
#define SHOOTSUBHSM_H

#include "ES_Configure.h"
#include "ES_Framework.h"

// Fire nBalls at a target cm away. Returns SHOT_DONE (param = balls fired) when finished.
// Used inside the opponent and tower sub-HSMs.
uint8_t InitShootSubHSM(uint8_t nBalls, uint16_t cm);
ES_Event RunShootSubHSM(ES_Event ThisEvent);

#endif
