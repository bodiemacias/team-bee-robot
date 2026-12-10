// LaserEvadeSubHSM.c - off the tape: something is under 4 in from a laser, or we are stuck.
// No gyro steering, just small moves with a laser check after each one.
//   LE_BACK  : back up a little
//   LE_FACE  : (if shooting) turn left about 90 so the shooter faces it
//   LE_SHOOT : fire OBSTACLE_BALLS (it may be the opponent)
//   LE_TURN  : turn LE_STEP_DEG toward the side with more room
//              (stuck with nothing seen: it is beside us where the lasers can't see, turn around instead)
//   LE_LOOK  : clear? (center + the laser on the turn side, or all 3 with LE_CLEAR_ALL)
//              -> one more step (room for the robot's sides) -> EVADE_DONE
//              not clear -> LE_TURN again
//   a full turn and still not clear -> EVADE_DONE anyway (backing up again would back into it)
#include <stdio.h>
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "BOARD.h"
#include "Pins.h"
#include "RobotHSM.h"
#include "LaserEvadeSubHSM.h"
#include "ShootSubHSM.h"
#include "ShooterService.h"
#include "Motion.h"
#include "Motors.h"
#include "Distance.h"
#include "EventCheckers.h"

// TUNE
#define LE_BACK_MS    300     // back up this long first (no sensors behind: keep it short)
#define LE_CLEAR_MM   300     // lasers farther than this = clear
#define LE_CLEAR_ALL  0       // 1 = all 3 lasers must be clear. 0 = only the center and the one on the turn side
                              //     (the one on the other side may still see it, the extra step gives room)
#define LE_STEP_DEG   20      // turn this much, then look
#define LE_MAX_DEG    360     // turned this far and still not clear: go on anyway
#define LE_STUCK_DEG  180     // stuck with nothing seen: turn this much
#define LOOK_MS       150     // stopped: wait this long for fresh laser readings
#define LE_CM         30      // shot distance if the lasers lost it

typedef enum { InitPSubState, LE_BACK, LE_FACE, LE_SHOOT, LE_LOOK, LE_TURN } LEState_t;
static const char *Names[] = { "Init", "LE_BACK", "LE_FACE", "LE_SHOOT", "LE_LOOK", "LE_TURN" };

static LEState_t CurrentState = InitPSubState;
static uint8_t shoot;                 // 1 = shoot it after backing up
static uint8_t stuck;                 // 1 = stuck, no laser saw anything
static uint8_t extraDone;             // 1 = took the extra step after clear
static int16_t stepDeg;               // size of the next turn
static int32_t startHeading;          // facing it when the evade started
static int32_t aimHeading;            // where it is: the laser that saw it closest
static int8_t dir;                    // turn this way: +1 right, -1 left
static int16_t turned;                // degrees turned while looking
static uint8_t fired;
static uint16_t objMm;                // closest laser after backing up

static uint16_t Closest(void){
    uint16_t l = Laser_GetMM(LASER_L), c = Laser_GetMM(LASER_C), r = Laser_GetMM(LASER_R);
    uint16_t m = (l < c) ? l : c;
    return (r < m) ? r : m;
}

static uint8_t Clear(void){
    uint16_t lead;                                   // the side we turn toward
    if (dir < 0) lead = Laser_GetMM(LASER_L);
    else lead = LASER_R_AHEAD ? Laser_GetMM(LASER_R) : Laser_SideMM();   // right laser pointing right: our right side
    if (LE_CLEAR_ALL) return Closest() > LE_CLEAR_MM;
    return Laser_GetMM(LASER_C) > LE_CLEAR_MM && lead > LE_CLEAR_MM;
}

// Angle (x10) from the robot center to something straight ahead of a side laser, mm away
static int32_t SideAngle(uint16_t mm){
    return (int32_t)573 * LASER_SIDE_MM / (mm + LASER_AHEAD_MM);   // 573 = 57.3 deg per radian, x10
}

static void ShooterOff(void){
    ES_Event e;
    e.EventType = SHOOTER_OFF;
    e.EventParam = 0;
    PostShooterService(e);
}

uint8_t InitLaserEvadeSubHSM(uint8_t sawIt){
    shoot = sawIt && Robot_ShootObstacle();
    stuck = !sawIt;
    extraDone = 0;
    startHeading = Heading();
    {
        uint16_t l = Laser_GetMM(LASER_L), c = Laser_GetMM(LASER_C), r = Laser_GetMM(LASER_R);
        aimHeading = startHeading;                // it is straight ahead of the laser that sees it closest
        if (l < c && l < r) aimHeading -= SideAngle(l);
        else if (r < c && r < l) aimHeading += SideAngle(r);
    }
    fired = 0;
    printf("Evade: L=%u C=%u R=%u mm, beacon %u, shoot %u\r\n", Laser_GetMM(LASER_L), Laser_GetMM(LASER_C),
           Laser_GetMM(LASER_R), Sensors_OppSeen(), shoot);
    CurrentState = InitPSubState;
    return RunLaserEvadeSubHSM(INIT_EVENT).EventType == ES_NO_EVENT;
}

ES_Event RunLaserEvadeSubHSM(ES_Event ThisEvent){
    uint8_t makeTransition = FALSE;
    LEState_t nextState = CurrentState;
    ES_EventTyp_t t = ThisEvent.EventType;
    uint8_t subT = (t == ES_TIMEOUT && ThisEvent.EventParam == SUB_TIMER);

    if (t == TAPE_SENSOR_TRIPPED) {           // only backing up and turning in place
        ThisEvent.EventType = ES_NO_EVENT;
        return ThisEvent;
    }

    switch (CurrentState) {
    case InitPSubState:
        if (t == ES_INIT) {
            nextState = LE_BACK; makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case LE_BACK:
        if (t == ES_ENTRY) {
            turned = 0;
            Motors_Set(-BACK_SPEED, -BACK_SPEED);
            ES_Timer_InitTimer(SUB_TIMER, LE_BACK_MS);
        } else if (t == ES_EXIT) {
            Motors_Stop();
        } else if (subT) {
            objMm = Closest();
            if (LASER_R_AHEAD) dir = (Laser_GetMM(LASER_L) > Laser_GetMM(LASER_R)) ? -1 : 1;   // more room on that side
            else dir = (Laser_GetMM(LASER_L) < Laser_GetMM(LASER_C) && Laser_SideMM() > LE_CLEAR_MM) ? 1 : -1;
                 // right laser points right: turn left, unless the obstacle is on the left and our right side is open
            stepDeg = stuck ? LE_STUCK_DEG : LE_STEP_DEG;
            nextState = shoot ? LE_FACE : LE_TURN; makeTransition = TRUE;   // always turn at least one step
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case LE_FACE:                             // shooter faces the laser that saw it
        if (t == ES_ENTRY) Turn_To(aimHeading + DEG(SHOOTER_OFFSET_DEG));
        else if (t == TURN_DONE) {
            nextState = LE_SHOOT; makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case LE_SHOOT:
        if (t == ES_ENTRY) {
            uint16_t cm = (objMm < 1500) ? (objMm + LASER_AHEAD_MM) / 10 : LE_CM;
            InitShootSubHSM(OBSTACLE_BALLS, cm);
            break;
        }
        ThisEvent = RunShootSubHSM(ThisEvent);
        if (ThisEvent.EventType == SHOT_DONE) {
            fired = ThisEvent.EventParam;
            Robot_ObstacleShot(fired);
            ShooterOff();
            shoot = 0;
            dir = -1;                         // already turned left of it: keep going left
            nextState = LE_LOOK; makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case LE_LOOK:                             // stopped: wait for fresh readings, then check
        if (t == ES_ENTRY) {
            ES_Timer_InitTimer(SUB_TIMER, LOOK_MS);
        } else if (subT) {
            if (Clear() && extraDone) {
                printf("Evade: clear\r\n");
                ThisEvent.EventType = EVADE_DONE;
                ThisEvent.EventParam = fired;
                break;
            }
            if (Clear()) extraDone = 1;       // one more step so the robot's sides clear it too
            if (turned < LE_MAX_DEG) nextState = LE_TURN;
            else {
                printf("Evade: never cleared, going on\r\n");
                ThisEvent.EventType = EVADE_DONE;
                ThisEvent.EventParam = fired;
                break;
            }
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case LE_TURN:
        if (t == ES_ENTRY) {
            turned += stepDeg;
            Turn_By(dir * stepDeg);
            stepDeg = LE_STEP_DEG;
        } else if (t == TURN_DONE) {
            nextState = LE_LOOK; makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    default:
        break;
    }

    if (makeTransition) {
        RunLaserEvadeSubHSM(EXIT_EVENT);
        CurrentState = nextState;
        printf("Evade -> %s\r\n", Names[CurrentState]);
        RunLaserEvadeSubHSM(ENTRY_EVENT);
    }
    return ThisEvent;
}