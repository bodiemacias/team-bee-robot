// TowerSubHSM.c - center on the tower, read the banner, shoot.
#include <stdio.h>
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "BOARD.h"
#include "RobotHSM.h"
#include "Pins.h"
#include "TowerSubHSM.h"
#include "ShootSubHSM.h"
#include "EventCheckers.h"
#include "TapeService.h"
#include "Motion.h"
#include "Motors.h"
#include "Distance.h"

// Centering (from the tape)
#define CENTER_TIMED      0      // turn 90, back to tape
#define CENTER_TIMED_TRIM 1      // turn 90, back to tape, small beacon sweep
#define CENTER_LEFT_FIND  2      // turn left until the right beacon
#define CENTER_MODE       CENTER_TIMED
#define FACE_DEG          90
#define USE_BACK_TO_TAPE  0      // 1 = back up until the center sensor is on the tape (0 = skip)
#define BACK_TAPE_MAX_MS  1500
#define SWEEP_SPEED       75     // trim and left find spins, same as scan
#define TOWER_HANDLE_BUMPS 1     // bump here: move off it, keep going
#define BUMP_OFF_MS       250
#define UNDO_BACKUP       1      // after shooting, drive back onto the tape

// Trim (mode 1)
#define TRIM_DEG          30     // beacons at +/-9.5 deg (D = 12"), plus beam width
#define TRIM_MAX_FIX_DEG  15
#define TRIM_BIAS_DEG     0

// Left find (mode 2)
#define FIND_IGNORE_DEG   200
#define FIND_MAX_DEG      330
#define HALF_GAP_DEG      10     // atan(2 / D): beacon between holes, 2" from center

// From the field (not simple run)
#define AIM_SWEEP_DEG     20
#define APPROACH_SPEED    60
#define BOUNDARY_NEAR_MM  600
#define CROSS_POSSIBLE_MS 4000
#define STOP_MM           0
#define LOST_MS           800
#define APPROACH_MAX_MS   12000
#define A_SWEEP_DEG       15
#define SCAN_RIGHT_DEG    60

// Banner + aiming
#define BACK_OFF_SHOT_MS  600    // back up this long before shooting (undone after)
#define BANNER_USE_LASERS 1
#define BANNER_SAMPLES    10
#define BANNER_MAX_MM     250    // closer = banner/tower there. Tower face ~180 mm from the tape
#define C_POST_MM         200     // added to the center laser (it sees the post under the middle hole)
#define AIM_L_DEG         -18    // atan(4 / D), D = robot center to tower (12")
#define AIM_C_DEG         0
#define AIM_R_DEG         18
#define SHOTS_PER_TOWER   1
#define UNKNOWN_SHOOT_ALL 0      // banner not found: 1 = try all 3 holes, 0 = center only
#define TOWER_FIXED_CM    1
#define DEFAULT_TOWER_CM  30     // robot center to tower, 12"

#define TICK_MS 20
#define HOLE_L 0
#define HOLE_C 1
#define HOLE_R 2

typedef enum {
    InitPSubState, TURN_TO, AIM_SWEEP_START, AIM_SWEEP, APPROACH, ARRIVE,
    A_SWEEP_START, A_SWEEP, GOTO_A, SCAN_RIGHT, FIND_A, CENTER, BACK_TO_TAPE,
    TRIM_START, TRIM, BACK_OFF_SHOT, READ_BANNER, AIM_HOLE, FIRE, LEAVE,
    BUMP_OFF, UNDO_TURN, UNDO_FWD
} TowerState_t;

static const char *Names[] = {
    "Init", "TURN_TO", "AIM_SWEEP_START", "AIM_SWEEP", "APPROACH", "ARRIVE",
    "A_SWEEP_START", "A_SWEEP", "GOTO_A", "SCAN_RIGHT", "FIND_A", "CENTER", "BACK_TO_TAPE",
    "TRIM_START", "TRIM", "BACK_OFF_SHOT", "READ_BANNER", "AIM_HOLE", "FIRE", "LEAVE",
    "BUMP_OFF", "UNDO_TURN", "UNDO_FWD"
};
static const int16_t holeAim[3] = { AIM_L_DEG, AIM_C_DEG, AIM_R_DEG };

static TowerState_t CurrentState = InitPSubState;
static uint8_t startMode;
static int32_t guess, driveHeading, hA, centerHeading, faceHeading;
static Span_t span;
static uint32_t approachStart, lastSeen, backStart;
static uint8_t driving, blind, phase, findArmed;
static int32_t bOn;
static uint8_t backedUp, trimmed, trimStartOn;
static uint8_t holes[3], nHoles, holeIdx, shotsEach, fired;
static uint32_t sum[3];
static uint8_t cnt[3], samples;
static uint16_t towerCm;
static TowerState_t bumpReturn;          // state to go back to after a bump
static int8_t bumpDir;                   // +1 forward, -1 back
static uint32_t backMs;                  // how long we backed up

static uint8_t ArrivedCheck(uint8_t tapeBits){
    if (!(tapeBits & TAPE_FRONT_MASK)) return FALSE;
    if (CrossIgnore_Active()) return FALSE;
    if (Laser_GetMM(LASER_C) < BOUNDARY_NEAR_MM) return TRUE;
    return (ES_Timer_GetTime() - approachStart > CROSS_POSSIBLE_MS);
}

static void DecideBanner(void){
    uint16_t avg[3];
    uint8_t i, nearL, nearC, nearR;
    for (i = 0; i < 3; i++) avg[i] = cnt[i] ? (uint16_t)(sum[i] / cnt[i]) : LASER_NONE_MM;
    towerCm = DEFAULT_TOWER_CM;
    if (!TOWER_FIXED_CM && avg[HOLE_C] != LASER_NONE_MM) towerCm = avg[HOLE_C] / 10;
    printf("Banner: L=%u C=%u R=%u mm\r\n", avg[0], avg[1], avg[2]);

    // C can hit the post under the middle hole: add C_POST_MM to it, and check the sides first
    nearL = avg[HOLE_L] < BANNER_MAX_MM;
    nearC = avg[HOLE_C] + C_POST_MM < BANNER_MAX_MM;
    nearR = avg[HOLE_R] < BANNER_MAX_MM;
    nHoles = 1; shotsEach = SHOTS_PER_TOWER;
    if (BANNER_USE_LASERS && nearL && !nearR) holes[0] = HOLE_L;
    else if (BANNER_USE_LASERS && nearR && !nearL) holes[0] = HOLE_R;
    else if (BANNER_USE_LASERS && nearC && !nearL && !nearR) holes[0] = HOLE_C;
    else if (UNKNOWN_SHOOT_ALL) {
        holes[0] = HOLE_L; holes[1] = HOLE_C; holes[2] = HOLE_R;   // not sure: try all 3
        nHoles = 3; shotsEach = 1;
        printf("Banner: unknown, shooting all 3\r\n");
        return;
    } else {
        holes[0] = HOLE_C;                                          // not sure: center only
        printf("Banner: unknown, shooting center\r\n");
        return;
    }
    printf("Banner: hole %c\r\n", "LCR"[holes[0]]);
}

uint8_t InitTowerSubHSM(uint8_t mode, int32_t headingX10){
    startMode = mode;
    guess = (mode == START_FROM_SCAN) ? headingX10 : Heading();
    fired = 0;
    driving = 0;
    backedUp = 0;
    trimmed = 0;
    backMs = 0;
    CurrentState = InitPSubState;
    return RunTowerSubHSM(INIT_EVENT).EventType == ES_NO_EVENT;
}

ES_Event RunTowerSubHSM(ES_Event ThisEvent){
    uint8_t makeTransition = FALSE;
    TowerState_t nextState = CurrentState;
    ES_EventTyp_t t = ThisEvent.EventType;
    uint8_t tick = (t == ES_TIMEOUT && ThisEvent.EventParam == TICK_TIMER);
    uint8_t subT = (t == ES_TIMEOUT && ThisEvent.EventParam == SUB_TIMER);

    if (t == TAPE_SENSOR_TRIPPED && CurrentState != APPROACH) {
        ThisEvent.EventType = ES_NO_EVENT;
        return ThisEvent;
    }

    // bump: move away, then carry on
    if (TOWER_HANDLE_BUMPS && t == BUMPER_PRESSED && CurrentState != APPROACH) {
        uint8_t still = (CurrentState == READ_BANNER || CurrentState == FIRE || CurrentState == BUMP_OFF);
        if (ThisEvent.EventParam && !still) {
            Turn_Cancel();
            bumpDir = (ThisEvent.EventParam & BUMP_BACK_MASK) ? 1 : -1;
            if (CurrentState == BACK_TO_TAPE) {
                uint32_t ms = ES_Timer_GetTime() - backStart;
                backMs = (ms > BUMP_OFF_MS) ? ms - BUMP_OFF_MS : 0;
                backedUp = 1;
                bumpReturn = (CENTER_MODE == CENTER_TIMED_TRIM && startMode == START_AT_TAPE && !trimmed)
                             ? TRIM_START : READ_BANNER;
            } else if (CurrentState == TRIM) bumpReturn = TRIM_START;
            else if (CurrentState == BACK_OFF_SHOT) bumpReturn = AIM_HOLE;
            else if (CurrentState == UNDO_FWD) bumpReturn = LEAVE;
            else bumpReturn = CurrentState;
            printf("Tower: bump\r\n");
            nextState = BUMP_OFF; makeTransition = TRUE;
        }
        ThisEvent.EventType = ES_NO_EVENT;
    }

    if (!makeTransition) switch (CurrentState) {
    case InitPSubState:
        if (t == ES_INIT) {
            nextState = (startMode == START_FROM_SCAN)  ? TURN_TO :
                        (startMode == START_FROM_SIGHT) ? AIM_SWEEP_START : ARRIVE;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    // From the field (not simple run)
    case TURN_TO:
        if (t == ES_ENTRY) Turn_To(guess);
        else if (t == TURN_DONE) { nextState = AIM_SWEEP_START; makeTransition = TRUE; }
        break;

    case AIM_SWEEP_START:
        if (t == ES_ENTRY) Turn_To(guess - DEG(AIM_SWEEP_DEG));
        else if (t == TURN_DONE) { nextState = AIM_SWEEP; makeTransition = TRUE; }
        break;

    case AIM_SWEEP:
        if (t == ES_ENTRY) {
            Span_Reset(&span, Sensors_Tower() != 0);
            Turn_BySpeed(2 * AIM_SWEEP_DEG, SWEEP_SPEED);
        } else if (t == TOWER_BEACON) {
            Span_Update(&span, ThisEvent.EventParam != 0);
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (t == TURN_DONE) {
            Span_Close(&span);
            driveHeading = span.seen ? Span_Mid(&span) : guess;
            blind = !span.seen;
            nextState = APPROACH; makeTransition = TRUE;
        }
        break;

    case APPROACH:
        if (t == ES_ENTRY) {
            if (!driving) {
                driving = 1;
                approachStart = ES_Timer_GetTime();
                CrossIgnore_Start();
            }
            lastSeen = ES_Timer_GetTime();
            Drive_Straight(APPROACH_SPEED, driveHeading);
            ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
        } else if (t == ES_EXIT) {
            Motors_Stop();
            ES_Timer_StopTimer(TICK_TIMER);
        } else if (tick) {
            Drive_Straight(APPROACH_SPEED, driveHeading);
            if (Sensors_Tower()) lastSeen = ES_Timer_GetTime();
            if (ES_Timer_GetTime() - approachStart > APPROACH_MAX_MS) {
                printf("Tower: approach timed out\r\n");
                ThisEvent.EventType = TARGET_LOST;
                break;
            }
            if (STOP_MM > 0 && Laser_GetMM(LASER_C) < STOP_MM) { nextState = ARRIVE; makeTransition = TRUE; }
            else if (!blind && ES_Timer_GetTime() - lastSeen > LOST_MS) {
                guess = Heading();
                nextState = AIM_SWEEP_START; makeTransition = TRUE;
            }
            ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (t == TAPE_SENSOR_TRIPPED) {
            if (ArrivedCheck(ThisEvent.EventParam)) { nextState = ARRIVE; makeTransition = TRUE; }
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (t == TRACKWIRE && ThisEvent.EventParam) {
            nextState = ARRIVE; makeTransition = TRUE;
        }
        break;

    case ARRIVE:                                      // stopped: pick how to center
        if (t == ES_ENTRY) {
            ES_Timer_InitTimer(SUB_TIMER, 1);
        } else if (subT) {
            Motors_Stop();
            guess = Heading();
            if (startMode != START_AT_TAPE) {
                nextState = A_SWEEP_START;           // already facing the tower
            } else if (CENTER_MODE == CENTER_LEFT_FIND) {
                nextState = FIND_A;
            } else {
                faceHeading = guess + DEG(FACE_DEG);
                centerHeading = faceHeading;
                nextState = CENTER;
            }
            makeTransition = TRUE;
        }
        break;

    case A_SWEEP_START:                               // from the field: find beacon A, then B
        if (t == ES_ENTRY) Turn_To(guess - DEG(A_SWEEP_DEG));
        else if (t == TURN_DONE) { nextState = A_SWEEP; makeTransition = TRUE; }
        break;

    case A_SWEEP:
        if (t == ES_ENTRY) {
            Span_Reset(&span, Sensors_Tower() != 0);
            Turn_BySpeed(2 * A_SWEEP_DEG, SWEEP_SPEED);
        } else if (t == TOWER_BEACON) {
            Span_Update(&span, ThisEvent.EventParam != 0);
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (t == TURN_DONE) {
            Span_Close(&span);
            hA = span.seen ? Span_Mid(&span) : guess;
            printf("Tower: beacon A at %ld\r\n", (long)hA / 10);
            nextState = GOTO_A; makeTransition = TRUE;
        }
        break;

    case GOTO_A:
        if (t == ES_ENTRY) Turn_To(hA);
        else if (t == TURN_DONE) { nextState = SCAN_RIGHT; makeTransition = TRUE; }
        break;

    case SCAN_RIGHT:
        if (t == ES_ENTRY) {
            phase = Sensors_Tower() ? 0 : 1;
            Turn_BySpeed(SCAN_RIGHT_DEG, SWEEP_SPEED);
        } else if (t == TOWER_BEACON) {
            uint8_t on = (ThisEvent.EventParam != 0);
            if (phase == 0 && !on) phase = 1;
            else if (phase == 1 && on) { phase = 2; bOn = Heading(); }
            else if (phase == 2 && !on) {
                int32_t hB = (bOn + Heading()) / 2;
                Turn_Cancel();
                centerHeading = (hA + hB) / 2;
                printf("Tower: beacon B at %ld, center %ld\r\n", (long)hB / 10, (long)centerHeading / 10);
                nextState = CENTER; makeTransition = TRUE;
            }
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (t == TURN_DONE) {
            if (phase == 2) centerHeading = (hA + (bOn + Heading()) / 2) / 2;
            else {
                centerHeading = hA - DEG(HALF_GAP_DEG);
                printf("Tower: no beacon B, center %ld\r\n", (long)centerHeading / 10);
            }
            nextState = CENTER; makeTransition = TRUE;
        }
        break;

    case FIND_A:                                      // turn left until the right beacon
        if (t == ES_ENTRY) {
            findArmed = 0;
            Span_Reset(&span, 0);
            Turn_BySpeed(-FIND_MAX_DEG, SWEEP_SPEED);
            ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
        } else if (t == ES_EXIT) {
            ES_Timer_StopTimer(TICK_TIMER);
        } else if (tick) {
            if (!findArmed && guess - Heading() >= DEG(FIND_IGNORE_DEG) && !Sensors_Tower()) {
                findArmed = 1;
                printf("Tower: looking for beacon\r\n");
            }
            ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (t == TOWER_BEACON) {
            if (findArmed) {
                Span_Update(&span, ThisEvent.EventParam != 0);
                if (span.seen && !span.on) {
                    Turn_Cancel();
                    hA = Span_Mid(&span);
                    centerHeading = hA - DEG(HALF_GAP_DEG);
                    printf("Tower: right beacon at %ld, center %ld\r\n", (long)hA / 10, (long)centerHeading / 10);
                    nextState = CENTER; makeTransition = TRUE;
                }
            }
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (t == TURN_DONE) {
            Span_Close(&span);
            if (span.seen) centerHeading = Span_Mid(&span) - DEG(HALF_GAP_DEG);
            else centerHeading = guess + DEG(FACE_DEG);
            printf("Tower: no clean beacon, center %ld\r\n", (long)centerHeading / 10);
            nextState = CENTER; makeTransition = TRUE;
        }
        break;

    case CENTER:                                      // turn to the center heading
        if (t == ES_ENTRY) Turn_To(centerHeading);
        else if (t == TURN_DONE) {
            nextState = (USE_BACK_TO_TAPE && !backedUp) ? BACK_TO_TAPE : READ_BANNER;   // read close, then back off
            makeTransition = TRUE;
        }
        break;

    case BACK_TO_TAPE:                                // back up until center sensor on tape
        if (t == ES_ENTRY) {
            backStart = ES_Timer_GetTime();
            if (!(Tape_Get() & TAPE_FC)) Motors_Set(-BACK_SPEED, -BACK_SPEED);
            ES_Timer_InitTimer(TICK_TIMER, 1);
        } else if (t == ES_EXIT) {
            Motors_Stop();
            ES_Timer_StopTimer(TICK_TIMER);
        } else if (tick) {
            uint8_t onTape = (Tape_Get() & TAPE_FC) ? 1 : 0;
            uint8_t tooLong = ES_Timer_GetTime() - backStart > BACK_TAPE_MAX_MS;
            if (onTape || tooLong) {
                backMs = ES_Timer_GetTime() - backStart;
                if (tooLong) printf("Tower: back to tape timed out\r\n");
                backedUp = 1;
                nextState = (CENTER_MODE == CENTER_TIMED_TRIM && startMode == START_AT_TAPE && !trimmed)
                            ? TRIM_START : READ_BANNER;
                makeTransition = TRUE;
            } else {
                Motors_Set(-BACK_SPEED, -BACK_SPEED);
                ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
            }
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case TRIM_START:                                  // go to the sweep start
        if (t == ES_ENTRY) Turn_To(faceHeading - DEG(TRIM_DEG));
        else if (t == TURN_DONE) { nextState = TRIM; makeTransition = TRUE; }
        break;

    case TRIM:                                        // middle of all beacon light = tower center
        if (t == ES_ENTRY) {
            trimStartOn = Sensors_Tower() ? 1 : 0;
            Span_Reset(&span, trimStartOn);
            Turn_BySpeed(2 * TRIM_DEG, SWEEP_SPEED);
        } else if (t == TOWER_BEACON) {
            Span_Update(&span, ThisEvent.EventParam != 0);
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (t == TURN_DONE) {
            uint8_t endOn = span.on;
            Span_Close(&span);
            int32_t mid = Span_Mid(&span) + DEG(TRIM_BIAS_DEG);
            int32_t fix = mid - faceHeading;
            trimmed = 1;
            centerHeading = faceHeading;
            if (!span.seen) printf("Tower: trim saw no beacon, keeping 90\r\n");
            else if (trimStartOn || endOn) printf("Tower: trim beacon on at sweep edge, keeping 90\r\n");
            else if (fix > DEG(TRIM_MAX_FIX_DEG) || fix < -DEG(TRIM_MAX_FIX_DEG))
                printf("Tower: trim %ld deg too big, keeping 90\r\n", (long)fix / 10);
            else {
                centerHeading = mid;
                printf("Tower: trim %ld deg\r\n", (long)fix / 10);
            }
            nextState = CENTER; makeTransition = TRUE;
        }
        break;

    case BACK_OFF_SHOT:                               // banner read: back up a bit before shooting
        if (t == ES_ENTRY) {
            if (BACK_OFF_SHOT_MS > 0) Motors_Set(-BACK_SPEED, -BACK_SPEED);
            ES_Timer_InitTimer(SUB_TIMER, BACK_OFF_SHOT_MS > 0 ? BACK_OFF_SHOT_MS : 1);
        } else if (t == ES_EXIT) {
            Motors_Stop();
        } else if (subT) {
            backMs += BACK_OFF_SHOT_MS;               // undone after shooting
            nextState = AIM_HOLE; makeTransition = TRUE;
        }
        break;

    case READ_BANNER:                                 // average the 3 lasers (close, before backing off)
        if (t == ES_ENTRY) {
            uint8_t i;
            for (i = 0; i < 3; i++) { sum[i] = 0; cnt[i] = 0; }
            samples = 0;
            ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
        } else if (t == ES_EXIT) {
            ES_Timer_StopTimer(TICK_TIMER);
        } else if (tick) {
            uint8_t i;
            for (i = 0; i < 3; i++) {
                uint16_t mm = Laser_GetMM(i);
                if (mm != LASER_NONE_MM) { sum[i] += mm; cnt[i]++; }
            }
            if (++samples >= BANNER_SAMPLES) {
                DecideBanner();
                holeIdx = 0;
                nextState = BACK_OFF_SHOT; makeTransition = TRUE;
            } else {
                ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
            }
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case AIM_HOLE:                                    // point the shooter at the hole
        if (t == ES_ENTRY) Turn_To(centerHeading + DEG(holeAim[holes[holeIdx]]) + DEG(SHOOTER_OFFSET_DEG));
        else if (t == TURN_DONE) { nextState = FIRE; makeTransition = TRUE; }
        break;

    case FIRE:                                        // shoot
        if (t == ES_ENTRY) {
            printf("Tower: firing %u at hole %c, %u cm\r\n", shotsEach, "LCR"[holes[holeIdx]], towerCm);
            InitShootSubHSM(shotsEach, towerCm);
            break;
        }
        ThisEvent = RunShootSubHSM(ThisEvent);
        if (ThisEvent.EventType == SHOT_DONE) {
            fired += ThisEvent.EventParam;
            if (++holeIdx < nHoles && ThisEvent.EventParam == shotsEach) nextState = AIM_HOLE;
            else nextState = (UNDO_BACKUP && backMs > TICK_MS) ? UNDO_TURN : LEAVE;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case LEAVE:                                       // face along the tape, done
        if (t == ES_ENTRY) Turn_To(guess);
        else if (t == TURN_DONE) {
            ThisEvent.EventType = TARGET_DONE;
            ThisEvent.EventParam = fired;
        }
        break;

    case BUMP_OFF:                                    // move off what we hit
        if (t == ES_ENTRY) {
            Motors_Set(bumpDir * BACK_SPEED, bumpDir * BACK_SPEED);
            ES_Timer_InitTimer(SUB_TIMER, BUMP_OFF_MS);
        } else if (t == ES_EXIT) {
            Motors_Stop();
        } else if (subT) {
            nextState = bumpReturn; makeTransition = TRUE;
        }
        break;

    case UNDO_TURN:                                   // face the tower again
        if (t == ES_ENTRY) Turn_To(centerHeading);
        else if (t == TURN_DONE) { nextState = UNDO_FWD; makeTransition = TRUE; }
        break;

    case UNDO_FWD:                                    // forward as long as we backed up
        if (t == ES_ENTRY) {
            backStart = ES_Timer_GetTime();
            Motors_Set(BACK_SPEED, BACK_SPEED);
            ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
        } else if (t == ES_EXIT) {
            Motors_Stop();
            ES_Timer_StopTimer(TICK_TIMER);
        } else if (tick) {
            if (ES_Timer_GetTime() - backStart >= backMs) { nextState = LEAVE; makeTransition = TRUE; }
            else ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    default:
        break;
    }

    if (makeTransition && (ThisEvent.EventType == TURN_DONE || ThisEvent.EventType == TRACKWIRE ||
                           ThisEvent.EventType == ES_TIMEOUT))
        ThisEvent.EventType = ES_NO_EVENT;

    if (makeTransition) {
        RunTowerSubHSM(EXIT_EVENT);
        CurrentState = nextState;
        printf("Tower -> %s\r\n", Names[CurrentState]);
        RunTowerSubHSM(ENTRY_EVENT);
    }
    return ThisEvent;
}