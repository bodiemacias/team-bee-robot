// EvadeSubHSM.c - old bumper EVADE: move away from the bumper we hit,
// turn away from that side, then return EVADE_DONE.
// Only built when USE_BUMPERS is 1 (Pins.h). With bumpers off, LaserEvadeSubHSM does this job.
// Same moves as the Roach (Lab 0):
//   front hit -> back up, back hit -> drive forward, then turn away from the hit side
//   hit front and back at once -> skip the move, just turn
//   repeat hits (a corner) -> each turn gets longer, until it drives clear for CLEAR_MS
// New hits during evade restart the maneuver with the new info.
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "BOARD.h"
#include "Pins.h"
#if USE_BUMPERS
#include "RobotHSM.h"
#include "EvadeSubHSM.h"
#include "BumperService.h"
#include "Motors.h"

// TUNE (Roach values; the robot is heavier, so raise the times if it doesn't get far enough)
#define MOVE_SPEED    70
#define MOVE_MS       400    // back up / drive forward this long
#define TURN_SPEED    70
#define TURN_MS       350    // first turn away (about 90 deg on the Roach)
#define TURN_STEP_MS  175    // added to the turn for each repeat hit
#define TURN_MAX_MS   1200   // longest turn
#define CLEAR_MS      1500   // no hits for this long after an evade -> turns go back to TURN_MS

typedef enum { InitPSubState, MOVE_AWAY, TURN_AWAY } EvadeState_t;
static EvadeState_t CurrentState = InitPSubState;
static int8_t moveDir = -1;              // -1 back up, +1 go forward
static int8_t turnDir = 1;               // +1 turn right, -1 turn left
static uint8_t hitBump = 0;              // bumpers that started this move
static uint16_t turnMs = TURN_MS;        // grows with repeat hits
static uint32_t lastEvadeEnd = 0;        // time the last evade finished

// Repeat hits make the next turn longer
static void Escalate(void){
    turnMs += TURN_STEP_MS;
    if (turnMs > TURN_MAX_MS) turnMs = TURN_MAX_MS;
}

// Work out which way to move and turn from the last bump
static void Decide(void){
    uint8_t bump = RobotHSM_LastBump() | Bumpers_Get();
    uint8_t front = (bump & BUMP_FRONT_MASK) ? 1 : 0;
    uint8_t back  = (bump & BUMP_BACK_MASK) ? 1 : 0;
    uint8_t right = (bump & BUMP_RIGHT_MASK) ? 1 : 0;

    hitBump = RobotHSM_LastBump();
    if (front && back) moveDir = 0;          // boxed in: just turn
    else moveDir = back ? 1 : -1;            // hit behind -> go forward, else back up
    turnDir = right ? -1 : 1;                // hit on the right -> turn left
}

uint8_t InitEvadeSubHSM(void){
    // Hit again soon after the last evade: probably a corner
    if (lastEvadeEnd && ES_Timer_GetTime() - lastEvadeEnd < CLEAR_MS) Escalate();
    else turnMs = TURN_MS;
    CurrentState = InitPSubState;
    return RunEvadeSubHSM(INIT_EVENT).EventType == ES_NO_EVENT;
}

ES_Event RunEvadeSubHSM(ES_Event ThisEvent){
    uint8_t makeTransition = FALSE;
    EvadeState_t nextState = CurrentState;
    uint8_t timeout = (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == SUB_TIMER);

    if (ThisEvent.EventType == TAPE_SENSOR_TRIPPED) {   // only backing up and turning
        ThisEvent.EventType = ES_NO_EVENT;
        return ThisEvent;
    }

    // A new bump while evading: longer turn, start over with the new direction
    if (ThisEvent.EventType == BUMPER_PRESSED && ThisEvent.EventParam != 0 && CurrentState != InitPSubState) {
        Escalate();
        nextState = MOVE_AWAY;
        makeTransition = TRUE;
        ThisEvent.EventType = ES_NO_EVENT;
    }

    switch (CurrentState) {
    case InitPSubState:
        if (ThisEvent.EventType == ES_INIT) {
            nextState = MOVE_AWAY;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case MOVE_AWAY:
        if (ThisEvent.EventType == ES_ENTRY) {
            Decide();
            if (moveDir == 0) {                  // boxed in: go straight to the turn
                nextState = TURN_AWAY; makeTransition = TRUE;
                break;
            }
            Motors_Set(moveDir * MOVE_SPEED, moveDir * MOVE_SPEED);
            ES_Timer_InitTimer(SUB_TIMER, MOVE_MS);
        } else if (timeout) {
            if (Bumpers_Get() & hitBump) Escalate();   // still pressed: didn't get away
            nextState = TURN_AWAY; makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case TURN_AWAY:
        if (ThisEvent.EventType == ES_ENTRY) {
            Motors_Set(turnDir * TURN_SPEED, -turnDir * TURN_SPEED);
            ES_Timer_InitTimer(SUB_TIMER, turnMs);
        } else if (ThisEvent.EventType == ES_EXIT) {
            Motors_Stop();
        } else if (timeout) {
            lastEvadeEnd = ES_Timer_GetTime();
            ThisEvent.EventType = EVADE_DONE;    // up to the top HSM
        }
        break;

    default:
        break;
    }

    if (makeTransition) {
        RunEvadeSubHSM(EXIT_EVENT);
        CurrentState = nextState;
        RunEvadeSubHSM(ENTRY_EVENT);
    }
    return ThisEvent;
}
#endif
