#ifndef SCANSUBHSM_H
#define SCANSUBHSM_H

#include <stdint.h>
#include "ES_Configure.h"
#include "ES_Framework.h"

#define TGT_OPP    1
#define TGT_TOWER  2

typedef struct {
    uint8_t  type;       // TGT_OPP / TGT_TOWER
    uint8_t  bits;       // tower: TWR_15 | TWR_25 seen
    int32_t  heading;    // middle of the span, x10
    int16_t  width;      // span width, x10
    uint16_t mm;         // closest center-laser reading inside the span (9999 = none)
} Target_t;

// Turn once in place and log every beacon seen. Returns SCAN_DONE.
uint8_t InitScanSubHSM(void);
ES_Event RunScanSubHSM(ES_Event ThisEvent);

// Results of the last scan
uint8_t Scan_Count(void);
const Target_t *Scan_Get(uint8_t i);
uint8_t Scan_FindOpp(Target_t *out);          // widest opponent span; 0 if none
uint8_t Scan_NearestTower(Target_t *out);     // closest tower (by laser); 0 if none
void    Scan_PrintResults(void);

#endif
