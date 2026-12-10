#ifndef TAPESERVICE_H
#define TAPESERVICE_H

#include "ES_Configure.h"
#include "ES_Framework.h"

uint8_t InitTapeService(uint8_t Priority);
uint8_t PostTapeService(ES_Event ThisEvent);
ES_Event RunTapeService(ES_Event ThisEvent);
uint8_t Tape_Get(void);             // current debounced TAPE_xx bits

#endif
