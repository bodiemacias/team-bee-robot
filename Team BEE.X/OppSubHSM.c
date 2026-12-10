// OppSubHSM.c - OPPONENT: center on the 2 kHz beacon with the gyro, then shoot.
//   TURN_TO (from scan) -> SWEEP_START -> SWEEP -> AIM -> [BACK_UP] -> AIM_SHOOT -> FIRE -> TARGET_DONE
//   AIM faces the beacon (lasers read the distance there); AIM_SHOOT adds SHOOTER_OFFSET_DEG
// Centering with ONE detector: sweep across the beacon, note where it turned on and
// off, then point at the middle.
#include <stdio.h>
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "BOARD.h"
#include "RobotHSM.h"
#include "Pins.h"
#include "OppSubHSM.h"
#include "ShootSubHSM.h"
#include "EventCheckers.h"
#include "Motion.h"
#include "Motors.h"
#include "Distance.h"

// TUNE
#define SWEEP_DEG       25      // sweep +/- this around where we think it is
#define SWEEP_WIDE_DEG  50      // second try if the first sweep sees nothing
#define SWEEP_SPEED     75      // slow, so the narrow detector catches it
#define AIM_TRIM_DEG    0       // shooter points a bit off the detector? correct it here (+ = right)
#define MIN_SHOT_CM     40      // closer than this: back up first
#define BACKUP_SPEED    (-BACK_SPEED)
#define BACKUP_MS       600

typedef enum { InitPSubState, TURN_TO, SWEEP_START, SWEEP, AIM, BACK_UP, AIM_SHOOT, FIRE } OppState_t;
static OppState_t CurrentState = InitPSubState;
static uint8_t startMode;
static int32_t guess;            // where we think the beacon is
static int32_t aimHeading;      // facing the beacon
static uint16_t oppCm;           // distance read while facing it
static uint8_t balls;
static uint8_t triedWide;
static int16_t sweepDeg;
static Span_t span;

uint8_t InitOppSubHSM(uint8_t mode, int32_t headingX10, uint8_t nBalls){
    startMode = mode;
    guess = (mode == START_FROM_SCAN) ? headingX10 : Heading();
    balls = nBalls;
    triedWide = 0;
    sweepDeg = SWEEP_DEG;
    CurrentState = InitPSubState;
    return RunOppSubHSM(INIT_EVENT).EventType == ES_NO_EVENT;
}

ES_Event RunOppSubHSM(ES_Event ThisEvent){
    uint8_t makeTransition = FALSE;
    OppState_t nextState = CurrentState;
    uint8_t tick = (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == TICK_TIMER);

    // Turning in place: tape here is the start cross. Only BACK_UP cares about tape.
    if (ThisEvent.EventType == TAPE_SENSOR_TRIPPED && CurrentState != BACK_UP) {
        ThisEvent.EventType = ES_NO_EVENT;
        return ThisEvent;
    }

    switch (CurrentState) {
    case InitPSubState:
        if (ThisEvent.EventType == ES_INIT) {
            nextState = (startMode == START_FROM_SCAN) ? TURN_TO : SWEEP_START;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case TURN_TO:                                   // face the heading from the scan
        if (ThisEvent.EventType == ES_ENTRY) Turn_To(guess);
        else if (ThisEvent.EventType == TURN_DONE) {
            nextState = SWEEP_START; makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case SWEEP_START:                               // go to the left end of the sweep
        if (ThisEvent.EventType == ES_ENTRY) Turn_To(guess - DEG(sweepDeg));
        else if (ThisEvent.EventType == TURN_DONE) {
            nextState = SWEEP; makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case SWEEP:                                     // sweep right across the beacon
        if (ThisEvent.EventType == ES_ENTRY) {
            Span_Reset(&span, Sensors_Opp());
            Turn_BySpeed(2 * sweepDeg, SWEEP_SPEED);
        } else if (ThisEvent.EventType == OPP_BEACON) {
            Span_Update(&span, ThisEvent.EventParam ? 1 : 0);
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (ThisEvent.EventType == TURN_DONE) {
            Span_Close(&span);
            if (span.seen) {
                aimHeading = Span_Mid(&span) + DEG(AIM_TRIM_DEG);
                nextState = AIM;
            } else if (!triedWide) {
                triedWide = 1;
                sweepDeg = SWEEP_WIDE_DEG;
                nextState = SWEEP_START;
            } else {
                printf("Opp: not found\r\n");
                ThisEvent.EventType = TARGET_LOST;  // up to the top HSM
                break;
            }
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case AIM:
        if (ThisEvent.EventType == ES_ENTRY) Turn_To(aimHeading);
        else if (ThisEvent.EventType == TURN_DONE) {
            nextState = (Distance_GetCM() < MIN_SHOT_CM) ? BACK_UP : AIM_SHOOT;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case BACK_UP:                                   // too close for the shooter
        if (ThisEvent.EventType == ES_ENTRY) {
            Drive_Straight(BACKUP_SPEED, aimHeading);
            ES_Timer_InitTimer(SUB_TIMER, BACKUP_MS);
            ES_Timer_InitTimer(TICK_TIMER, 20);
        } else if (ThisEvent.EventType == ES_EXIT) {
            Motors_Stop();
            ES_Timer_StopTimer(TICK_TIMER);
        } else if (tick) {
            Drive_Straight(BACKUP_SPEED, aimHeading);
            ES_Timer_InitTimer(TICK_TIMER, 20);
            ThisEvent.EventType = ES_NO_EVENT;
        } else if ((ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == SUB_TIMER) ||
                   (ThisEvent.EventType == TAPE_SENSOR_TRIPPED && (ThisEvent.EventParam & TAPE_BACK_MASK))) {
            nextState = AIM_SHOOT; makeTransition = TRUE;   // far enough, or back at the boundary
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (ThisEvent.EventType == TAPE_SENSOR_TRIPPED) {
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case AIM_SHOOT:                                 // remember the distance, swing the shooter onto it
        if (ThisEvent.EventType == ES_ENTRY) {
            oppCm = Distance_GetCM();
            Turn_To(aimHeading + DEG(SHOOTER_OFFSET_DEG));
        } else if (ThisEvent.EventType == TURN_DONE) {
            nextState = FIRE; makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case FIRE:
        if (ThisEvent.EventType == ES_ENTRY) {
            printf("Opp: firing %u at %u cm\r\n", balls, oppCm);
            InitShootSubHSM(balls, oppCm);
            break;
        }
        ThisEvent = RunShootSubHSM(ThisEvent);
        if (ThisEvent.EventType == SHOT_DONE) ThisEvent.EventType = TARGET_DONE;  // param = fired
        break;

    default:
        break;
    }

    if (makeTransition) {
        RunOppSubHSM(EXIT_EVENT);
        CurrentState = nextState;
        RunOppSubHSM(ENTRY_EVENT);
    }
    return ThisEvent;
}
