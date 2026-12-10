// FindSubHSM.c - FIND_TARGET: spin in place; if a full turn finds nothing,
// drive a bit and spin again. Beacon events pass up to the top HSM.
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "BOARD.h"
#include "RobotHSM.h"
#include "FindSubHSM.h"
Motors.h

// TUNE
#define SPIN_SPEED      70      // slow enough for the detectors to catch the beacon
#define FULL_TURN_MS    4000    // time for one full turn at SPIN_SPEED
#define WANDER_SPEED    70
#define WANDER_MS       1200

typedef enum { InitPSubState, SPIN_SCAN, WANDER } FindState_t;
static FindState_t CurrentState = InitPSubState;

uint8_t InitFindSubHSM(void)
{
    CurrentState = InitPSubState;
    return RunFindSubHSM(INIT_EVENT).EventType == ES_NO_EVENT;
}

ES_Event RunFindSubHSM(ES_Event ThisEvent)
{
    uint8_t makeTransition = FALSE;
    FindState_t nextState = CurrentState;

    switch (CurrentState) {
    case InitPSubState:
        if (ThisEvent.EventType == ES_INIT) {
            nextState = SPIN_SCAN;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case SPIN_SCAN:
        if (ThisEvent.EventType == ES_ENTRY) {
            Motors_Set(SPIN_SPEED, -SPIN_SPEED);
            ES_Timer_InitTimer(FIND_TIMER, FULL_TURN_MS);
        } else if (ThisEvent.EventType == ES_EXIT) {
            Motors_Stop();
        } else if (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == FIND_TIMER) {
            nextState = WANDER;                 // full turn, nothing found
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case WANDER:
        if (ThisEvent.EventType == ES_ENTRY) {
            Motors_Set(WANDER_SPEED, WANDER_SPEED);
            ES_Timer_InitTimer(FIND_TIMER, WANDER_MS);
        } else if (ThisEvent.EventType == ES_EXIT) {
            Motors_Stop();
        } else if (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == FIND_TIMER) {
            nextState = SPIN_SCAN;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    default:
        break;
    }

    if (makeTransition) {
        RunFindSubHSM(EXIT_EVENT);
        CurrentState = nextState;
        RunFindSubHSM(ENTRY_EVENT);
    }
    return ThisEvent;
}
