#ifndef EDGESUBHSM_H
#define EDGESUBHSM_H

#include <stdint.h>
#include "ES_Configure.h"
#include "ES_Framework.h"

#define EDGE_FROM_TAPE  0   // just drove onto the tape: get on it, turn left along it
#define EDGE_RESUME     1   // already lined up along the tape
#define EDGE_NO_TAPE    2   // test at home: no tape, drive straight, go around boxes

// EDGE_FAILED param
#define EDGE_LOST       0   // lost the tape, or could not get around a box
#define EDGE_ENDED      1   // the tape ended straight ahead (a cross arm, not the edge): drive out from here

// Ride the edge tape (tape and towers on the right), go around boxes on it.
// Returns AT_TOWER (stopped at a banner), AT_CORNER (corner stop) or EDGE_FAILED.
uint8_t InitEdgeSubHSM(uint8_t mode);
ES_Event RunEdgeSubHSM(ES_Event ThisEvent);
void    Edge_SetCornerStop(uint8_t n);   // stop at the nth corner from now (AT_CORNER), no banner stops
int32_t Edge_CornerFrom(void);           // heading of the strip before that corner, x10
uint8_t Edge_TapeHeading(int32_t *heading);   // 1 = known: average heading along this strip, x10
int32_t Edge_StripHeading(void);         // heading of the last strip it was sure of, x10 (tape on the right)
int16_t Edge_EndTurnDeg(void);           // cross arm end: degrees to turn back before driving out

#endif