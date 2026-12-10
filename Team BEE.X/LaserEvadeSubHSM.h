#ifndef LASEREVADESUBHSM_H
#define LASEREVADESUBHSM_H

#include <stdint.h>
#include "ES_Configure.h"
#include "ES_Framework.h"

// Off the tape: a laser is under 4 in (or we are stuck). Back up, shoot it if allowed,
// turn toward the side with more room until the lasers are clear.
// sawIt: 1 = a laser saw something (may shoot it), 0 = stuck with nothing seen (no shot)
// Returns EVADE_DONE (param = balls fired).
uint8_t InitLaserEvadeSubHSM(uint8_t sawIt);
ES_Event RunLaserEvadeSubHSM(ES_Event ThisEvent);

#endif
