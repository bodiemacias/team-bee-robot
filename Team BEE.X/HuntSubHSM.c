// HuntSubHSM.c - find the opponent with the beacon detector (facing forward) and drive up to it.
//   HT_SPIN   : spin in place until the beacon comes on, keep turning until it goes off
//               (a full turn without it: TARGET_DONE 0, RobotHSM moves and tries again)
//   HT_CENTER : turn back to the middle of where it was on
//   HT_DRIVE  : drive straight at it. Center laser under HUNT_STOP_MM: shoot it.
//               Beacon off for HUNT_LOST_MS and nothing ahead on the laser: HT_REWIND, then HT_SPIN again.
//               Edge tape, stuck or too long: TARGET_DONE 0
//               (tape with the opponent in laser range ahead is the cross, not the edge)
//   HT_REWIND : turn left HUNT_BACK_DEG, so the next spin (to the right) finds it again quickly
//   HT_AIM    : turn the shooter to it
//   HT_FIRE   : fire every ball left (HUNT_ALL_BALLS) or OBSTACLE_BALLS -> TARGET_DONE (param = balls fired)
#include <stdio.h>
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "BOARD.h"
#include "Pins.h"
#include "RobotHSM.h"
#include "HuntSubHSM.h"
#include "ShootSubHSM.h"
#include "ShooterService.h"
#include "Tapeservice.h"
#include "EventCheckers.h"
#include "Motion.h"
#include "Motors.h"
#include "Distance.h"

// TUNE
#define HUNT_SPIN_DEG   380     // one spin looking for the beacon (a bit past a full turn)
#define HUNT_SPIN_SPEED 75
#define HUNT_SPEED      60      // driving at the opponent
#define HUNT_STOP_MM    450     // center laser closer than this = shoot it
#define HUNT_MAX_MS     6000    // driving this long without getting there: give up, move and try again
#define CROSS_ZONE_MS   1500    // started on the center cross: tape this early is the cross
#define HUNT_ALL_BALLS  1       // 1 = fire every ball left at it (in case some jam). 0 = OBSTACLE_BALLS
#define HUNT_SEE_MM     800     // center laser sees it this close: tape before it is the cross (it is on the field)
#define HUNT_LOST_MS    1500    // driving: beacon off this long (and nothing on the center laser) = lost it
#define HUNT_BACK_DEG   40      // lost it: turn left this much before spinning right again
#define TICK_MS         20

typedef enum { InitPSubState, HT_SPIN, HT_CENTER, HT_DRIVE, HT_REWIND, HT_AIM, HT_FIRE } HuntState_t;
static HuntState_t CurrentState = InitPSubState;

static uint8_t nearCross;       // 1 = started at (or near) the center cross
static uint8_t oppArmed;        // spin: 0 = beacon was on at the start, wait until it goes off
static uint8_t oppOn;           // spin: beacon on right now
static int32_t oppFirst;        // spin: heading where it came on
static int32_t target;          // heading of the opponent
static uint8_t droveYet;        // 0 = no drive yet in this hunt
static uint32_t crossStart;     // first drive of this hunt (cross zone)
static uint32_t driveStart;
static uint32_t lastSeen;       // drive: last time the beacon was on
static uint8_t offTape;         // drive: 1 = off the tape we started on (the cross)
static uint8_t nearTicks;
static uint16_t shotMm;
static int32_t shotHeading;     // heading of the opponent when it fired
static uint8_t fired;

int32_t Hunt_ShotHeading(void){ return shotHeading; }

uint8_t InitHuntSubHSM(uint8_t nearCenter){
    fired = 0;
    nearCross = nearCenter;
    droveYet = 0;
    CurrentState = InitPSubState;
    return RunHuntSubHSM(INIT_EVENT).EventType == ES_NO_EVENT;
}

ES_Event RunHuntSubHSM(ES_Event ThisEvent){
    uint8_t makeTransition = FALSE;
    HuntState_t nextState = CurrentState;
    ES_EventTyp_t t = ThisEvent.EventType;

    if (t == TAPE_SENSOR_TRIPPED) {             // the drive reads the tape itself
        ThisEvent.EventType = ES_NO_EVENT;
        return ThisEvent;
    }

    switch (CurrentState) {
    case InitPSubState:
        if (t == ES_INIT) {
            nextState = HT_SPIN; makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case HT_SPIN:                                     // turn until the beacon comes on and goes off again
        if (t == ES_ENTRY) {
            oppArmed = !Sensors_Opp();
            oppOn = 0;
            printf("Hunt: looking for the beacon\r\n");
            Turn_BySpeed(HUNT_SPIN_DEG, HUNT_SPIN_SPEED);
            ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
        } else if (t == ES_EXIT) {
            ES_Timer_StopTimer(TICK_TIMER);
        } else if (t == ES_TIMEOUT && ThisEvent.EventParam == TICK_TIMER) {
            uint8_t opp = Sensors_Opp();
            if (!oppArmed) {
                if (!opp) oppArmed = 1;
            } else if (opp && !oppOn) {
                oppOn = 1;
                oppFirst = Heading();
            } else if (!opp && oppOn) {               // passed it: go back to its middle
                Turn_Cancel();
                target = (oppFirst + Heading()) / 2;
                nextState = HT_CENTER; makeTransition = TRUE;
            }
            if (!makeTransition) ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (t == TURN_DONE) {
            if (oppOn) {                              // still on at the end of the spin
                target = (oppFirst + Heading()) / 2;
                nextState = HT_CENTER; makeTransition = TRUE;
                ThisEvent.EventType = ES_NO_EVENT;
            } else {
                ES_Timer_StopTimer(TICK_TIMER);
                printf("Hunt: no beacon in a full turn\r\n");
                ThisEvent.EventType = TARGET_DONE;
                ThisEvent.EventParam = 0;
            }
        }
        break;

    case HT_CENTER:                                   // face the middle of where the beacon was
        if (t == ES_ENTRY) {
            printf("Hunt: beacon at heading %ld\r\n", (long)(target / 10));
            Turn_To(target);
        } else if (t == TURN_DONE) {
            nextState = HT_DRIVE; makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case HT_DRIVE:                                    // straight at it until close enough
        if (t == ES_ENTRY) {
            driveStart = ES_Timer_GetTime();
            if (!droveYet) { droveYet = 1; crossStart = driveStart; }
            nearTicks = 0;
            lastSeen = driveStart;
            offTape = !(Tape_Get() & TAPE_FRONT_MASK);   // on the cross: that tape doesn't count
            Motors_Set(HUNT_SPEED, HUNT_SPEED);
            Progress_ResetFar();
            ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
        } else if (t == ES_EXIT) {
            Motors_Stop();
            ES_Timer_StopTimer(TICK_TIMER);
        } else if (t == ES_TIMEOUT && ThisEvent.EventParam == TICK_TIMER) {
            uint32_t now = ES_Timer_GetTime();
            uint16_t mm = Laser_GetMM(LASER_C);
            uint8_t tape = (Tape_Get() & TAPE_FRONT_MASK) ? 1 : 0;
            if (!tape) offTape = 1;
            if (nearCross && now - crossStart < CROSS_ZONE_MS) tape = 0;   // the cross
            if (mm < HUNT_SEE_MM) tape = 0;           // it is right there on the field: this tape is the cross
            if (mm < HUNT_STOP_MM) nearTicks++;
            else nearTicks = 0;
            if (Sensors_Opp()) lastSeen = now;
            ThisEvent.EventType = ES_NO_EVENT;

            if (nearTicks >= 2) {                     // close enough: shoot it
                printf("Hunt: at the opponent, %u mm\r\n", mm);
                shotMm = mm;
                nextState = HT_AIM; makeTransition = TRUE;
            } else if (tape && offTape) {
                printf("Hunt: tape before reaching it\r\n");
                Motors_Stop();
                ThisEvent.EventType = TARGET_DONE;
                ThisEvent.EventParam = 0;
            } else if (now - lastSeen > HUNT_LOST_MS && mm >= HUNT_SEE_MM) {   // beacon gone, nothing ahead
                printf("Hunt: lost the beacon\r\n");
                nextState = HT_REWIND; makeTransition = TRUE;
            } else if (Progress_Stuck() || now - driveStart > HUNT_MAX_MS) {
                printf("Hunt: stuck or never got there\r\n");
                Motors_Stop();
                ThisEvent.EventType = TARGET_DONE;
                ThisEvent.EventParam = 0;
            } else ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
        }
        break;

    case HT_REWIND:                                   // turn back left a bit, then spin right again
        if (t == ES_ENTRY) Turn_BySpeed(-HUNT_BACK_DEG, HUNT_SPIN_SPEED);
        else if (t == TURN_DONE) {
            nextState = HT_SPIN; makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case HT_AIM:                                      // shooter toward it
        if (t == ES_ENTRY) {
            shotHeading = Heading();
            Turn_To(shotHeading + DEG(SHOOTER_OFFSET_DEG));
        } else if (t == TURN_DONE) {
            nextState = HT_FIRE; makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case HT_FIRE:
        if (t == ES_ENTRY) {
            uint8_t n = (HUNT_ALL_BALLS && Shooter_Ammo() > OBSTACLE_BALLS) ? Shooter_Ammo() : OBSTACLE_BALLS;
            printf("Hunt: firing %u\r\n", n);
            InitShootSubHSM(n, (shotMm + LASER_AHEAD_MM) / 10);
            break;
        }
        ThisEvent = RunShootSubHSM(ThisEvent);
        if (ThisEvent.EventType == SHOT_DONE) {
            fired = ThisEvent.EventParam;
            printf("Hunt: fired %u\r\n", fired);
            ThisEvent.EventType = TARGET_DONE;
            ThisEvent.EventParam = fired;
        }
        break;

    default:
        break;
    }

    if (makeTransition) {
        RunHuntSubHSM(EXIT_EVENT);
        CurrentState = nextState;
        RunHuntSubHSM(ENTRY_EVENT);
    }
    return ThisEvent;
}