// ScanSubHSM.c - START SCAN: turn ~360 deg in place, slowly, and log the heading
// of every opponent / tower beacon seen, plus the center-laser distance there.
//   TURNING --TURN_DONE--> SCAN_DONE
// Tape is ignored (spinning in place on the start cross). Bumps go up to EVADE.
#include <stdio.h>
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "BOARD.h"
#include "RobotHSM.h"
#include "ScanSubHSM.h"
#include "EventCheckers.h"
#include "Motion.h"
#include "Distance.h"

// TUNE
#define SCAN_SPEED     75      // slow enough that the hooded detectors catch the beacons
#define SCAN_DEG       390     // a bit past 360 so a beacon at the start is logged whole
#define DUP_DEG        20      // same type within this of (heading - 360) = duplicate
#define TICK_MS        20      // laser sampling while a beacon is in view
#define MIN_WIDTH_DEG  1       // ignore spans narrower than this (noise)
#define MAX_TARGETS    8

typedef enum { InitPSubState, TURNING } ScanState_t;
static ScanState_t CurrentState = InitPSubState;

static Target_t targets[MAX_TARGETS];
static uint8_t count = 0;

static Span_t oppSpan, twrSpan;
static uint8_t oppArmed, twrArmed;        // 0 = was on at the start: wait for it to go off
static uint16_t oppMm, twrMm;
static uint8_t twrBits;

static void Add(uint8_t type, const Span_t *s, uint16_t mm, uint8_t bits){
    int32_t mid = Span_Mid(s);
    int16_t width = (int16_t)(s->lastOff - s->firstOn);
    uint8_t i;
    if (width < DEG(MIN_WIDTH_DEG)) return;
    for (i = 0; i < count; i++) {             // same beacon seen again past 360
        int32_t d = mid - DEG(360) - targets[i].heading;
        if (targets[i].type == type && d > -DEG(DUP_DEG) && d < DEG(DUP_DEG)) return;
    }
    if (count >= MAX_TARGETS) return;
    targets[count].type = type;
    targets[count].bits = bits;
    targets[count].heading = mid;
    targets[count].width = width;
    targets[count].mm = mm;
    count++;
}

uint8_t Scan_Count(void){ return count; }
const Target_t *Scan_Get(uint8_t i) { return (i < count) ? &targets[i] : 0; }

uint8_t Scan_FindOpp(Target_t *out){
    uint8_t i, found = 0;
    for (i = 0; i < count; i++) {
        if (targets[i].type == TGT_OPP && (!found || targets[i].width > out->width)) {
            *out = targets[i];
            found = 1;
        }
    }
    return found;
}

uint8_t Scan_NearestTower(Target_t *out){
    uint8_t i, found = 0;
    for (i = 0; i < count; i++) {
        if (targets[i].type == TGT_TOWER && (!found || targets[i].mm < out->mm)) {
            *out = targets[i];
            found = 1;
        }
    }
    return found;
}

void Scan_PrintResults(void){
    uint8_t i;
    printf("Scan: %u target(s)\r\n", count);
    for (i = 0; i < count; i++) {
        printf("  %s bits=%u heading=%ld.%ld width=%d mm=%u\r\n",
               targets[i].type == TGT_OPP ? "OPP  " : "TOWER", targets[i].bits,
               (long)(targets[i].heading / 10), (long)((targets[i].heading % 10 + 10) % 10),
               targets[i].width / 10, targets[i].mm);
    }
}

uint8_t InitScanSubHSM(void){
    CurrentState = InitPSubState;
    return RunScanSubHSM(INIT_EVENT).EventType == ES_NO_EVENT;
}

ES_Event RunScanSubHSM(ES_Event ThisEvent){
    uint8_t makeTransition = FALSE;
    ScanState_t nextState = CurrentState;

    // Spinning in place: tape here is the start cross
    if (ThisEvent.EventType == TAPE_SENSOR_TRIPPED) {
        ThisEvent.EventType = ES_NO_EVENT;
        return ThisEvent;
    }

    switch (CurrentState) {
    case InitPSubState:
        if (ThisEvent.EventType == ES_INIT) {
            nextState = TURNING; makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case TURNING:
        if (ThisEvent.EventType == ES_ENTRY) {
            count = 0;
            oppArmed = !Sensors_Opp();
            twrArmed = !Sensors_Tower();
            Span_Reset(&oppSpan, 0);
            Span_Reset(&twrSpan, 0);
            oppMm = twrMm = LASER_NONE_MM;
            twrBits = 0;
            Turn_BySpeed(SCAN_DEG, SCAN_SPEED);
            ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
        } else if (ThisEvent.EventType == ES_EXIT) {
            ES_Timer_StopTimer(TICK_TIMER);
            Turn_Cancel();
        } else if (ThisEvent.EventType == OPP_BEACON) {
            uint8_t on = ThisEvent.EventParam ? 1 : 0;
            if (!oppArmed) { if (!on) oppArmed = 1; }          // skip the partial span at the start
            else {
                Span_Update(&oppSpan, on);
                if (!on && oppSpan.seen) {
                    Add(TGT_OPP, &oppSpan, oppMm, 0);
                    Span_Reset(&oppSpan, 0);
                    oppMm = LASER_NONE_MM;
                }
            }
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (ThisEvent.EventType == TOWER_BEACON) {
            uint8_t on = ThisEvent.EventParam ? 1 : 0;
            if (!twrArmed) { if (!on) twrArmed = 1; }
            else {
                if (on) twrBits |= ThisEvent.EventParam;
                if (on != twrSpan.on) Span_Update(&twrSpan, on);
                if (!on && twrSpan.seen) {
                    Add(TGT_TOWER, &twrSpan, twrMm, twrBits);
                    Span_Reset(&twrSpan, 0);
                    twrMm = LASER_NONE_MM;
                    twrBits = 0;
                }
            }
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == TICK_TIMER) {
            uint16_t mm = Laser_GetMM(LASER_C);
            if (oppSpan.on && mm < oppMm) oppMm = mm;
            if (twrSpan.on && mm < twrMm) twrMm = mm;
            ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (ThisEvent.EventType == TURN_DONE) {
            if (oppSpan.on) { Span_Close(&oppSpan); Add(TGT_OPP, &oppSpan, oppMm, 0); }
            if (twrSpan.on) { Span_Close(&twrSpan); Add(TGT_TOWER, &twrSpan, twrMm, twrBits); }
            Scan_PrintResults();
            ThisEvent.EventType = SCAN_DONE;   // up to the top HSM
        }
        break;

    default:
        break;
    }

    if (makeTransition) {
        RunScanSubHSM(EXIT_EVENT);
        CurrentState = nextState;
        RunScanSubHSM(ENTRY_EVENT);
    }
    return ThisEvent;
}
