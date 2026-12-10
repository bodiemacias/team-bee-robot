#ifndef BUMPERSERVICE_H
#define BUMPERSERVICE_H

#include "ES_Configure.h"
#include "ES_Framework.h"

uint8_t InitBumperService(uint8_t Priority);
uint8_t PostBumperService(ES_Event ThisEvent);
ES_Event RunBumperService(ES_Event ThisEvent);
uint8_t Bumpers_Get(void);          // current debounced BUMP_xx bits

#endif
