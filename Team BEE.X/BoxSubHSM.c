// BoxSubHSM.c - no beacon: spin once and log everything the center laser sees
// closer than BOX_RANGE_MM, closest first. Then drive up to the closest one:
//   gets within VERIFY_MM without crossing tape = it is on the field: back off to BOX_STOP_MM,
//   turn the shooter to it, fire OBSTACLE_BALLS, back up to where it scanned.
//   crosses tape, loses it, never reaches it, or gets stuck = not sure it is on the field
//   (a person, a tower): back up and try the next one.
//   USE_OPP 1: boxes the beacon saw during the scan go first (and then only those),
//   and it only shoots if the beacon sees it on the way in.
//   BOX_SCAN -> BOX_FACE -> BOX_APPROACH -> BOX_BACKOFF -> BOX_AIM -> BOX_FIRE -> BOX_FACE_BACK -> BOX_BACKUP
// Start shot (startShot 1): spin, face where the beacon was (BEACON_ANGLE_DEG in Pins.h),
//   read the distance with the center laser, turn the shooter to it and fire from right here. Never drives.
//   BOX_SCAN -> BOX_FACE_OPP -> BOX_MEASURE -> BOX_AIM -> BOX_FIRE
// Returns TARGET_DONE (param = balls fired, 0 = nothing on the field found).
#include <stdio.h>
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "BOARD.h"
#include "Pins.h"
#include "RobotHSM.h"
#include "BoxSubHSM.h"
#include "ShootSubHSM.h"
#include "Tapeservice.h"
#include "EventCheckers.h"
#include "Motion.h"
#include "Motors.h"
#include "Distance.h"

// TUNE
#define BOX_RANGE_MM    1000    // from the robot center. Tape ~1016 from the field center, towers ~1190
#define SCAN_DEG        420     // past 360 so a box in view at the start is seen whole
#define SCAN_SPEED      75
#define MIN_WIDTH_DEG   4       // narrower = noise
#define MERGE_DEG       8       // gap smaller than this = same box
#define BOX_TRIM_DEG    0       // aim correction (+ = right)
#define VERIFY_MM       80      // got this close without crossing tape = it is on the field
#define BOX_STOP_MM     120     // then back off to this far and shoot
#define BACKOFF_MAX_MS  1000
#define APPROACH_SPEED  60
#define APPROACH_MAX_MS 5000    // never got close in this long: skip it
#define LOST_MM         150     // laser reads this much past the box = not looking at it: skip it
#define CROSS_ZONE_MS   2000    // scanning near the center: tape this early in the approach is the cross
#define START_MAX_MM    3000    // start shot: center laser reads farther than this toward the beacon = don't shoot
#define MEASURE_MS      300     // start shot: wait this long after turning for a fresh laser reading
#define TICK_MS         20
#define MAX_SPANS       8

typedef struct {
    int32_t first, last;        // headings x10 where it was seen
    uint16_t mm;                // closest laser reading
    uint8_t beacon;             // 1 = the opponent beacon was on while looking at it
} Box_t;

typedef enum { InitPSubState, BOX_SCAN, BOX_FACE, BOX_APPROACH, BOX_BACKOFF, BOX_AIM, BOX_FIRE,
               BOX_FACE_BACK, BOX_BACKUP, BOX_FACE_OPP, BOX_MEASURE } BoxState_t;
static BoxState_t CurrentState = InitPSubState;

static Box_t spans[MAX_SPANS];
static Box_t cur;
static uint8_t count, idx, fired;
static uint8_t armed;           // 0 = a box was in view at the start: wait until it clears
static uint8_t inBox;
static uint8_t skipped;         // 1 = not sure this one is on the field
static uint8_t offTape;         // approach: 1 = off the tape we started on (the cross)
static uint8_t nearCross;       // 1 = scanning at (or near) the center cross
static uint8_t startMode;       // 1 = start shot: only the beacon, never drives
static uint32_t approachStart, approachMs;   // how long it drove toward the box (backed up the same)
static uint32_t backoffStart;
static uint16_t shotMm;                      // laser distance for the shot
static uint8_t nearTicks, lostTicks;
static int32_t shotHeading;                  // heading of the box it fired at
static int32_t aimAt;                        // heading of the target (front laser on it)
static uint8_t sawBeacon;                    // approach: beacon seen on the way in
static uint8_t beaconSeen;                   // scan: beacon seen at all
static int32_t beaconFirst, beaconLast;      // scan: widest stretch of robot headings it was on
static uint8_t oppArmed;                     // scan: 0 = beacon on at the start: wait until it goes off
static uint8_t oppOn;                        // scan: beacon on right now
static int32_t oppFirst;                     // scan: heading where it came on

static int32_t BoxHeading(uint8_t i){
    return (spans[i].first + spans[i].last) / 2 + DEG(BOX_TRIM_DEG);
}

int32_t Box_ShotHeading(void){ return shotHeading; }

// Heading for the front to face the beacon (the detector points BEACON_ANGLE_DEG from the front)
uint8_t Box_BeaconHeading(int32_t *heading){
    *heading = (beaconFirst + beaconLast) / 2 + DEG(BEACON_ANGLE_DEG);
    return beaconSeen;
}

// The beacon just went off: keep the widest stretch it was on (reflections are narrower)
static void KeepBeacon(int32_t first, int32_t last){
    if (!beaconSeen || last - first > beaconLast - beaconFirst) {
        beaconFirst = first;
        beaconLast = last;
        beaconSeen = 1;
    }
}

static uint8_t Near(uint16_t mm){
    return mm != LASER_NONE_MM && (uint32_t)mm + LASER_AHEAD_MM < BOX_RANGE_MM;
}

// A span just ended: drop repeats, merge small gaps, drop noise
static void AddSpan(void){
    uint8_t i;
    for (i = 0; i < count; i++) {                                   // same box again past 360
        if (cur.first - DEG(360) <= spans[i].last && cur.last - DEG(360) >= spans[i].first) {
            spans[i].beacon |= cur.beacon;
            return;
        }
    }
    if (count && cur.first - spans[count - 1].last < DEG(MERGE_DEG)) {
        spans[count - 1].last = cur.last;
        if (cur.mm < spans[count - 1].mm) spans[count - 1].mm = cur.mm;
        spans[count - 1].beacon |= cur.beacon;
        return;
    }
    if (cur.last - cur.first < DEG(MIN_WIDTH_DEG)) return;
    if (count < MAX_SPANS) spans[count++] = cur;
}

// Beacon first (USE_OPP), then closest first
static uint8_t Before(const Box_t *a, const Box_t *b){
    if (USE_OPP && a->beacon != b->beacon) return a->beacon;
    return a->mm < b->mm;
}

static void SortClosest(void){
    uint8_t i, j;
    for (i = 0; i < count; i++) {
        for (j = i + 1; j < count; j++) {
            if (Before(&spans[j], &spans[i])) {
                Box_t t = spans[i];
                spans[i] = spans[j];
                spans[j] = t;
            }
        }
    }
}

static void PrintBoxes(void){
    uint8_t i;
    printf("Boxes: %u\r\n", count);
    for (i = 0; i < count; i++) {
        int32_t mid = (spans[i].first + spans[i].last) / 2;
        printf("  heading=%ld width=%ld mm=%u (from center) beacon=%u\r\n", (long)(mid / 10),
               (long)((spans[i].last - spans[i].first) / 10),
               (unsigned)(spans[i].mm + LASER_AHEAD_MM), spans[i].beacon);
    }
}

uint8_t InitBoxSubHSM(uint8_t nearCenter, uint8_t startShot){
    fired = 0;
    nearCross = nearCenter;
    startMode = startShot;
    CurrentState = InitPSubState;
    return RunBoxSubHSM(INIT_EVENT).EventType == ES_NO_EVENT;
}

ES_Event RunBoxSubHSM(ES_Event ThisEvent){
    uint8_t makeTransition = FALSE;
    BoxState_t nextState = CurrentState;
    ES_EventTyp_t t = ThisEvent.EventType;

    if (t == TAPE_SENSOR_TRIPPED) {             // the approach reads the tape itself
        ThisEvent.EventType = ES_NO_EVENT;
        return ThisEvent;
    }

    switch (CurrentState) {
    case InitPSubState:
        if (t == ES_INIT) {
            nextState = BOX_SCAN; makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case BOX_SCAN:
        if (t == ES_ENTRY) {
            count = 0; idx = 0; inBox = 0;
            beaconSeen = 0;
            oppArmed = !Sensors_Opp();
            oppOn = 0;
            armed = !Near(Laser_GetMM(LASER_C));
            Turn_BySpeed(SCAN_DEG, SCAN_SPEED);
            ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
        } else if (t == ES_EXIT) {
            ES_Timer_StopTimer(TICK_TIMER);
        } else if (t == ES_TIMEOUT && ThisEvent.EventParam == TICK_TIMER) {
            uint16_t mm = Laser_GetMM(LASER_C);
            uint8_t isNear = Near(mm);
            uint8_t opp = Sensors_Opp();
            if (!oppArmed) {                          // where the beacon is, even if it is too far away
                if (!opp) oppArmed = 1;
            } else if (opp && !oppOn) {
                oppOn = 1;
                oppFirst = Heading();
            } else if (!opp && oppOn) {
                oppOn = 0;
                KeepBeacon(oppFirst, Heading());
            }
            if (!armed) {
                if (!isNear) armed = 1;
            } else if (isNear && !inBox) {
                inBox = 1;
                cur.first = cur.last = Heading();
                cur.mm = mm;
                cur.beacon = opp;
            } else if (isNear) {
                cur.last = Heading();
                if (mm < cur.mm) cur.mm = mm;
                cur.beacon |= opp;
            } else if (inBox) {
                inBox = 0;
                AddSpan();
            }
            ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (t == TURN_DONE) {
            if (inBox) { inBox = 0; AddSpan(); }
            if (oppOn) { oppOn = 0; KeepBeacon(oppFirst, Heading()); }
            SortClosest();
            PrintBoxes();
            if (startMode) {                          // start: only the beacon, shoot from here
                if (beaconSeen) {
                    nextState = BOX_FACE_OPP; makeTransition = TRUE;
                    ThisEvent.EventType = ES_NO_EVENT;
                } else {
                    printf("Start: no beacon seen\r\n");
                    ThisEvent.EventType = TARGET_DONE;
                    ThisEvent.EventParam = 0;
                }
            } else if (count) {
                nextState = BOX_FACE; makeTransition = TRUE;
                ThisEvent.EventType = ES_NO_EVENT;
            } else {
                ThisEvent.EventType = TARGET_DONE;   // nothing found
                ThisEvent.EventParam = 0;
            }
        }
        break;

    case BOX_FACE:                                    // point the front laser at the box
        if (t == ES_ENTRY) {
            approachMs = 0;
            skipped = 0;
            shotMm = spans[idx].mm;
            aimAt = BoxHeading(idx);
            Turn_To(aimAt);
        } else if (t == TURN_DONE) {
            nextState = BOX_APPROACH; makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case BOX_APPROACH:                                // drive at it until very close
        if (t == ES_ENTRY) {
            approachStart = ES_Timer_GetTime();
            nearTicks = lostTicks = 0;
            sawBeacon = 0;
            offTape = !(Tape_Get() & TAPE_FRONT_MASK);   // on the cross: that tape doesn't count
            Motors_Set(APPROACH_SPEED, APPROACH_SPEED);
            Progress_Reset();
            ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
        } else if (t == ES_EXIT) {
            Motors_Stop();
            ES_Timer_StopTimer(TICK_TIMER);
            approachMs = ES_Timer_GetTime() - approachStart;
        } else if (t == ES_TIMEOUT && ThisEvent.EventParam == TICK_TIMER) {
            uint16_t mm = Laser_GetMM(LASER_C);
            uint8_t tape = (Tape_Get() & TAPE_FRONT_MASK) ? 1 : 0;
            if (Sensors_Opp()) sawBeacon = 1;
            if (!tape) offTape = 1;
            if (nearCross && ES_Timer_GetTime() - approachStart < CROSS_ZONE_MS) tape = 0;   // the cross
            if (mm < VERIFY_MM) nearTicks++;
            else nearTicks = 0;
            if (mm > spans[idx].mm + LOST_MM) lostTicks++;
            else lostTicks = 0;

            if (tape && offTape) printf("Box %u: tape before reaching it, skipping\r\n", idx + 1);
            else if (lostTicks >= 3) printf("Box %u: lost it, skipping\r\n", idx + 1);
            else if (ES_Timer_GetTime() - approachStart > APPROACH_MAX_MS) printf("Box %u: never reached it, skipping\r\n", idx + 1);
            else if (Progress_Stuck()) printf("Box %u: stuck, skipping\r\n", idx + 1);
            else if (nearTicks >= 2 && USE_OPP && !sawBeacon) printf("Box %u: no beacon, not the opponent, skipping\r\n", idx + 1);
            else if (nearTicks >= 2) {                // reached it, no tape: on the field
                printf("Box %u: reached it\r\n", idx + 1);
                nextState = BOX_BACKOFF; makeTransition = TRUE;
                ThisEvent.EventType = ES_NO_EVENT;
                break;
            } else {
                ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
                ThisEvent.EventType = ES_NO_EVENT;
                break;
            }
            skipped = 1;
            nextState = BOX_BACKUP; makeTransition = TRUE;   // still facing it: back straight out
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case BOX_BACKOFF:                                 // back off to shooting distance
        if (t == ES_ENTRY) {
            backoffStart = ES_Timer_GetTime();
            Motors_Set(-APPROACH_SPEED, -APPROACH_SPEED);
            ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
        } else if (t == ES_EXIT) {
            uint32_t ran = ES_Timer_GetTime() - backoffStart;
            Motors_Stop();
            ES_Timer_StopTimer(TICK_TIMER);
            approachMs = (approachMs > ran) ? approachMs - ran : 0;   // that much closer to the scan spot
        } else if (t == ES_TIMEOUT && ThisEvent.EventParam == TICK_TIMER) {
            uint16_t mm = Laser_GetMM(LASER_C);
            if (mm >= BOX_STOP_MM || ES_Timer_GetTime() - backoffStart > BACKOFF_MAX_MS) {
                shotMm = (mm < 1500) ? mm : BOX_STOP_MM;
                nextState = BOX_AIM; makeTransition = TRUE;
            } else ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case BOX_AIM:
        if (t == ES_ENTRY) {
            printf("Box %u: aiming, %u mm\r\n", idx + 1, shotMm);
            Turn_To(aimAt + DEG(SHOOTER_OFFSET_DEG));
        } else if (t == TURN_DONE) {
            nextState = BOX_FIRE; makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case BOX_FIRE:
        if (t == ES_ENTRY) {
            shotHeading = aimAt;
            InitShootSubHSM(OBSTACLE_BALLS, (shotMm + LASER_AHEAD_MM) / 10);
            break;
        }
        ThisEvent = RunShootSubHSM(ThisEvent);
        if (ThisEvent.EventType == SHOT_DONE) {
            fired = ThisEvent.EventParam;
            printf("Box %u: fired %u\r\n", idx + 1, fired);
            if (approachMs > TICK_MS) {              // go back to where it scanned first
                nextState = BOX_FACE_BACK; makeTransition = TRUE;
                ThisEvent.EventType = ES_NO_EVENT;
            } else {
                ThisEvent.EventType = TARGET_DONE;
                ThisEvent.EventParam = fired;
            }
        }
        break;

    case BOX_FACE_BACK:                               // face the box again to back straight away
        if (t == ES_ENTRY) Turn_To(BoxHeading(idx));
        else if (t == TURN_DONE) {
            nextState = BOX_BACKUP; makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case BOX_BACKUP:                                  // back up as long as it drove in
        if (t == ES_ENTRY) {
            Motors_Set(-APPROACH_SPEED, -APPROACH_SPEED);
            ES_Timer_InitTimer(SUB_TIMER, approachMs > 0 ? approachMs : 1);
        } else if (t == ES_EXIT) {
            Motors_Stop();
        } else if (t == ES_TIMEOUT && ThisEvent.EventParam == SUB_TIMER) {
            idx++;
            if (USE_OPP && idx < count && spans[0].beacon && !spans[idx].beacon) idx = count;   // only beacon ones
            if (skipped && idx < count) {             // try the next one
                nextState = BOX_FACE; makeTransition = TRUE;
                ThisEvent.EventType = ES_NO_EVENT;
            } else {
                ThisEvent.EventType = TARGET_DONE;    // fired at one, or nothing left to try
                ThisEvent.EventParam = fired;
            }
        }
        break;

    case BOX_FACE_OPP:                                // start: point the front laser where the beacon was
        if (t == ES_ENTRY) {
            Box_BeaconHeading(&aimAt);
            printf("Start: beacon at heading %ld, facing it\r\n", (long)(aimAt / 10));
            Turn_To(aimAt);
        } else if (t == TURN_DONE) {
            nextState = BOX_MEASURE; makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case BOX_MEASURE:                                 // start: let the laser settle, then read the distance
        if (t == ES_ENTRY) {
            ES_Timer_InitTimer(SUB_TIMER, MEASURE_MS);
        } else if (t == ES_TIMEOUT && ThisEvent.EventParam == SUB_TIMER) {
            uint16_t mm = Laser_GetMM(LASER_C);
            if (mm < START_MAX_MM) {
                shotMm = mm;
                approachMs = 0;                       // never drove: nothing to back up
                nextState = BOX_AIM; makeTransition = TRUE;
                ThisEvent.EventType = ES_NO_EVENT;
            } else {
                printf("Start: laser sees nothing toward the beacon (%u mm), not shooting\r\n", mm);
                ThisEvent.EventType = TARGET_DONE;
                ThisEvent.EventParam = 0;
            }
        }
        break;

    default:
        break;
    }

    if (makeTransition) {
        RunBoxSubHSM(EXIT_EVENT);
        CurrentState = nextState;
        RunBoxSubHSM(ENTRY_EVENT);
    }
    return ThisEvent;
}