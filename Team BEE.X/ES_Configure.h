// ES_Configure.h - events, event checkers, timers, and services.

#ifndef CONFIGURE_H
#define CONFIGURE_H

// Keyboard mode: uncomment both to send events from the terminal.
//#define USE_KEYBOARD_INPUT
//#define POSTFUNCTION_FOR_KEYBOARD_INPUT PostRobotHSM

// Tattletale: prints every event a state machine receives.
//#define USE_TATTLETALE
//#define SUPPRESS_EXIT_ENTRY_IN_TATTLE

// Events: framework events first, then ours.
// EventNames[] must match this list in the same order.
typedef enum {
    ES_NO_EVENT, ES_ERROR,  // used to indicate an error from the service
    ES_INIT,                // used to transition from initial pseudo-state
    ES_ENTRY,               // used to enter a state
    ES_EXIT,                // used to exit a state
    ES_KEYINPUT,            // used to signify a key has been pressed
    ES_LISTEVENTS,          // used to list events in keyboard input
    ES_TIMEOUT,             // signals that the timer has expired
    ES_TIMERACTIVE,         // signals that a timer has become active
    ES_TIMERSTOPPED,        // signals that a timer has stopped
    // Our stuff starts here
    TAPE_SENSOR_TRIPPED,  // param = TAPE_xx bits
    BUMPER_PRESSED,       // param = BUMP_xx bits (only with USE_BUMPERS)
    OPP_BEACON,           // param = 1 on / 0 off (only with USE_OPP)
    BALL_SENSOR,          // -> Shooter, param = 1 ball / 0 none
    TURN_DONE,            // Motion -> HSM, param = 1 = gave up (stuck)
    SET_SHOT,             // -> Shooter, param = distance cm
    SET_SPEED,            // -> Shooter, param = flywheel speed percent (shooting test)
    FEED_BALL,            // -> Shooter
    SHOOTER_OFF,          // -> Shooter
    SHOOTER_READY,        // Shooter -> HSM
    BALL_FED,             // Shooter -> HSM
    FEED_FAILED,          // Shooter -> HSM (empty or jammed)
    TARGET_DONE,          // box sub -> top, param = balls fired
    AT_TOWER,             // edge sub -> top: stopped at a banner
    EDGE_FAILED,          // edge sub -> top
    SHOT_DONE,            // shoot sub -> parent, param = balls fired
    EVADE_DONE,           // evade sub -> top, param = balls fired
    AT_CORNER,            // edge sub -> top (corner stop on)
    NUMBEROFEVENTS,
} ES_EventTyp_t;

static const char *EventNames[] = {
    "ES_NO_EVENT",
    "ES_ERROR",
    "ES_INIT",
    "ES_ENTRY",
    "ES_EXIT",
    "ES_KEYINPUT",
    "ES_LISTEVENTS",
    "ES_TIMEOUT",
    "ES_TIMERACTIVE",
    "ES_TIMERSTOPPED",
    "TAPE_SENSOR_TRIPPED",
    "BUMPER_PRESSED",
    "OPP_BEACON",
    "BALL_SENSOR",
    "TURN_DONE",
    "SET_SHOT",
    "SET_SPEED",
    "FEED_BALL",
    "SHOOTER_OFF",
    "SHOOTER_READY",
    "BALL_FED",
    "FEED_FAILED",
    "TARGET_DONE",
    "AT_TOWER",
    "EDGE_FAILED",
    "SHOT_DONE",
    "EVADE_DONE",
    "AT_CORNER",
    "NUMBEROFEVENTS",
};

// Event checkers (defined in EventCheckers.c), comma separated.
#define EVENT_CHECK_HEADER "EventCheckers.h"
#define EVENT_CHECK_LIST CheckDistance, CheckTurn, CheckOppBeacon, CheckBallSensor, CheckTrackWire

// Timers: function each timer posts to. All 16 must be defined; unused = TIMER_UNUSED.
#define TIMER_UNUSED ((pPostFunc)0)
#define TIMER0_RESP_FUNC PostRobotHSM   // TOP_TIMER
#define TIMER1_RESP_FUNC PostRobotHSM   // SUB_TIMER
#define TIMER2_RESP_FUNC PostRobotHSM   // SHOOT_TIMER
#define TIMER3_RESP_FUNC PostRobotHSM   // TICK_TIMER
#define TIMER4_RESP_FUNC PostBumperService   // BUMPER_TIMER
#define TIMER5_RESP_FUNC PostTapeService   // TAPE_TIMER
#define TIMER6_RESP_FUNC PostShooterService   // SPINUP_TIMER
#define TIMER7_RESP_FUNC PostShooterService   // FEED_TIMER
#define TIMER8_RESP_FUNC TIMER_UNUSED
#define TIMER9_RESP_FUNC TIMER_UNUSED
#define TIMER10_RESP_FUNC TIMER_UNUSED
#define TIMER11_RESP_FUNC TIMER_UNUSED
#define TIMER12_RESP_FUNC TIMER_UNUSED
#define TIMER13_RESP_FUNC TIMER_UNUSED
#define TIMER14_RESP_FUNC TIMER_UNUSED
#define TIMER15_RESP_FUNC TIMER_UNUSED

// Timer names (keep in sync with the list above).
#define TOP_TIMER    0  // top HSM
#define SUB_TIMER    1  // active sub-HSM (one at a time)
#define SHOOT_TIMER  2  // nested shoot sub-HSM
#define TICK_TIMER   3  // periodic tick for driving states
#define BUMPER_TIMER 4
#define TAPE_TIMER   5
#define SPINUP_TIMER 6
#define FEED_TIMER   7

// Services
#define MAX_NUM_SERVICES 8
#define NUM_SERVICES 4          // update when adding a service

// Service 0: the robot HSM
#define SERV_0_HEADER "RobotHSM.h"
#define SERV_0_INIT InitRobotHSM
#define SERV_0_RUN RunRobotHSM
#define SERV_0_QUEUE_SIZE 8

// Service 1: TapeService
#if NUM_SERVICES > 1
#define SERV_1_HEADER "TapeService.h"
#define SERV_1_INIT InitTapeService
#define SERV_1_RUN RunTapeService
#define SERV_1_QUEUE_SIZE 3
#endif

// Service 2: BumperService
#if NUM_SERVICES > 2
#define SERV_2_HEADER "BumperService.h"
#define SERV_2_INIT InitBumperService
#define SERV_2_RUN RunBumperService
#define SERV_2_QUEUE_SIZE 3
#endif

// Service 3: ShooterService
#if NUM_SERVICES > 3
#define SERV_3_HEADER "ShooterService.h"
#define SERV_3_INIT InitShooterService
#define SERV_3_RUN RunShooterService
#define SERV_3_QUEUE_SIZE 5
#endif

#if NUM_SERVICES > 4
#define SERV_4_HEADER "TestService.h"
#define SERV_4_INIT TestServiceInit
#define SERV_4_RUN TestServiceRun
#define SERV_4_QUEUE_SIZE 3
#endif

#if NUM_SERVICES > 5
#define SERV_5_HEADER "TestService.h"
#define SERV_5_INIT TestServiceInit
#define SERV_5_RUN TestServiceRun
#define SERV_5_QUEUE_SIZE 3
#endif

#if NUM_SERVICES > 6
#define SERV_6_HEADER "TestService.h"
#define SERV_6_INIT TestServiceInit
#define SERV_6_RUN TestServiceRun
#define SERV_6_QUEUE_SIZE 3
#endif

#if NUM_SERVICES > 7
#define SERV_7_HEADER "TestService.h"
#define SERV_7_INIT TestServiceInit
#define SERV_7_RUN TestServiceRun
#define SERV_7_QUEUE_SIZE 3
#endif

// Keystrokes go to every service
#define POST_KEY_FUNC ES_PostAll

// Distribution lists (unused)
#define NUM_DIST_LISTS 0
#if NUM_DIST_LISTS > 0
#define DIST_LIST0 PostRobotHSM
#endif

#endif // 