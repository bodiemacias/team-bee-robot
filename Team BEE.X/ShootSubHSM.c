// ShootSubHSM.c - spin up, then feed nBalls one at a time.
//   SPIN_UP --SHOOTER_READY--> FEED --BALL_FED--> GAP --> FEED ... --> AFTER --> SHOT_DONE
// USE_UNJAM: each ball (after UNJAM_AFTER used) goes through UNJAM instead: flywheel at UNJAM_SPEED
// for UNJAM_MS (the shaking frees a stuck ball), then down to the shooting speed, wait UNJAM_SETTLE_MS, FEED.
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "BOARD.h"
#include "RobotHSM.h"
#include "ShooterService.h"
#include "ShootSubHSM.h"

// TUNE
#define READY_MAX_MS   3000    // shoot anyway if SHOOTER_READY never comes
#define GAP_MS         400     // flywheel recovery between balls
#define FEED_MAX_MS    3000    // safety if the shooter never answers
#define AFTER_MS       500     // last ball fed: hold still this long so it leaves the flywheel
#define USE_UNJAM      0       // 1 = rev up before each ball to shake a stuck ball loose. 0 = off
#define UNJAM_AFTER    0       // only after this many balls are used (0 = every ball)
#define UNJAM_SPEED    100     // shake the balls loose at this speed
#define UNJAM_MS       2000    // for this long (includes speeding up)
#define UNJAM_SHOT_SPEED 0     // then fire at this speed. 0 = the normal speed for the distance (ShotTable)
#define UNJAM_SETTLE_MS 1500   // wait this long for the flywheel to slow down to it before feeding

typedef enum { InitPSubState, SPIN_UP, FEED, GAP, AFTER, UNJAM } ShootState_t;
static ShootState_t CurrentState = InitPSubState;
static uint8_t toFire = 1, fired = 0;
static uint16_t distCm = 100;
static uint8_t unjamDown;          // UNJAM: 0 = shaking at UNJAM_SPEED, 1 = slowing down to the shooting speed
static uint8_t fullAmmo = 0;       // ball count when full (goes up again after Shooter_Reload)

// Balls used since the shooter was full
static uint8_t BallsUsed(void){
    uint8_t a = Shooter_Ammo();
    if (a > fullAmmo) fullAmmo = a;
    return fullAmmo - a;
}

// Next state before a ball: shake it loose first once the last balls are reached
static ShootState_t BeforeBall(void){
    return (USE_UNJAM && BallsUsed() >= UNJAM_AFTER) ? UNJAM : FEED;
}

static void ToShooter(ES_EventTyp_t type, uint16_t param){
    ES_Event e;
    e.EventType = type;
    e.EventParam = param;
    PostShooterService(e);
}

uint8_t InitShootSubHSM(uint8_t nBalls, uint16_t cm){
    toFire = nBalls;
    distCm = cm;
    fired = 0;
    CurrentState = InitPSubState;
    return RunShootSubHSM(INIT_EVENT).EventType == ES_NO_EVENT;
}

ES_Event RunShootSubHSM(ES_Event ThisEvent){
    uint8_t makeTransition = FALSE;
    ShootState_t nextState = CurrentState;
    uint8_t timeout = (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == SHOOT_TIMER);

    switch (CurrentState) {
    case InitPSubState:
        if (ThisEvent.EventType == ES_INIT) {
            nextState = (BeforeBall() == UNJAM) ? UNJAM : SPIN_UP;   // the unjam spins it up anyway
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case SPIN_UP:
        if (ThisEvent.EventType == ES_ENTRY) {
            ToShooter(SET_SHOT, distCm);
            ES_Timer_InitTimer(SHOOT_TIMER, READY_MAX_MS);
        } else if (ThisEvent.EventType == SHOOTER_READY || timeout) {
            nextState = BeforeBall(); makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case UNJAM:                                // flywheel at full: the shaking frees a stuck ball
        if (ThisEvent.EventType == ES_ENTRY) {
            unjamDown = 0;
            ToShooter(SET_SPEED, UNJAM_SPEED);
            ES_Timer_InitTimer(SHOOT_TIMER, UNJAM_MS);
        } else if (!unjamDown && timeout) {    // done shaking: back down to the shooting speed
            unjamDown = 1;
            if (UNJAM_SHOT_SPEED) ToShooter(SET_SPEED, UNJAM_SHOT_SPEED);
            else ToShooter(SET_SHOT, distCm);
            ES_Timer_InitTimer(SHOOT_TIMER, UNJAM_SETTLE_MS);
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (unjamDown && timeout) {     // slowed down: fire
            nextState = FEED; makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (ThisEvent.EventType == SHOOTER_READY) {
            ThisEvent.EventType = ES_NO_EVENT;   // timed here instead
        }
        break;

    case FEED:
        if (ThisEvent.EventType == ES_ENTRY) {
            ToShooter(FEED_BALL, 0);
            ES_Timer_InitTimer(SHOOT_TIMER, FEED_MAX_MS);
        } else if (ThisEvent.EventType == BALL_FED) {
            fired++;
            nextState = (fired < toFire) ? GAP : AFTER;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (ThisEvent.EventType == FEED_FAILED || timeout) {
            ThisEvent.EventType = SHOT_DONE;    // out of balls / jammed: report what we fired
            ThisEvent.EventParam = fired;
        }
        break;

    case GAP:
        if (ThisEvent.EventType == ES_ENTRY) {
            ES_Timer_InitTimer(SHOOT_TIMER, GAP_MS);
        } else if (timeout) {
            nextState = BeforeBall(); makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case AFTER:                                // ball still leaving: don't let the robot move yet
        if (ThisEvent.EventType == ES_ENTRY) {
            ES_Timer_InitTimer(SHOOT_TIMER, AFTER_MS);
        } else if (timeout) {
            ThisEvent.EventType = SHOT_DONE;
            ThisEvent.EventParam = fired;
        }
        break;

    default:
        break;
    }

    if (makeTransition) {
        RunShootSubHSM(EXIT_EVENT);
        CurrentState = nextState;
        RunShootSubHSM(ENTRY_EVENT);
    }
    return ThisEvent;
}