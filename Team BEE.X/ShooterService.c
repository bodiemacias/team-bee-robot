// ShooterService.c - fixed-angle shooter: double flywheel + loader wheel.
//   SET_SHOT(cm) -> look the speed up in ShotTable, ramp the flywheel to it,
//                   then SHOOTER_READY. Already at that speed -> SHOOTER_READY at once.
//   SET_SPEED(%) -> same, but this speed (shooting test, TEST_MODE 5)
//   FEED_BALL    -> loader runs FEED_PULSE_MS, which is one ball -> BALL_FED
//                   (out of ammo -> FEED_FAILED)
//   SHOOTER_OFF  -> both motors off
// USE_BALL_SENSOR 1 feeds off a sensor instead of the timer; the robot does not use it.
// Pins in Pins.h. PWM_Init() is already done by Motors_Init().
#include <stdio.h>
#include "BOARD.h"
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "Pins.h"
#include "ShooterService.h"
#include "RobotHSM.h"

// TUNE
#define AMMO_START       10
// balls loaded at the start
#define SPINUP_MS        3000    // wait after the ramp before feeding
#define RESPIN_MS        400     // flywheel already spinning, speed changed
#define LOADER_SPEED     100
// percent
#define FEED_TIMEOUT_MS  1500    // loader gives up if no ball passes
#define FEED_AFTER_MS    150     // loader is already off: wait this long for the ball to leave the flywheel
#define FEED_PULSE_MS    270     // only if USE_BALL_SENSOR = 0: run the loader this long per ball
#define RAMP_START       20      // flywheel ramp: first speed (percent)
#define RAMP_STEP        5       // added every RAMP_STEP_MS until the target speed
#define RAMP_STEP_MS     50      // 20 -> 67 takes about 0.5 s. Ramping keeps the battery from dipping

// Distance -> flywheel speed (percent). Between rows is blended.
// Keep rows sorted by distance.
// Range goes up with about the square of the speed, so these follow a curve, not a line.
// The flywheels will not turn slower than MIN_SPIN, so very short shots overshoot no matter what.
// Distance = robot center to the target. Find each row's speed with TEST_MODE 5,
// then check the whole table with TEST_MODE 8 (RobotHSM.c).
#define MIN_SPIN 38             // lowest speed the flywheels still turn at
typedef struct { uint16_t cm; uint8_t speed; } ShotRow_t;
static const ShotRow_t ShotTable[] = {
//    cm  speed
    {   5,  40 },
    {  10,  50 },     // under ~30 cm the wheels cannot spin slow enough: these overshoot
    {  20,  50 },
    {  30,  50 },
    {  40,  50 },
    {  50,  50 },
    {  60,  50 },
    {  70,  50 },
    {  80,  50 },
    {  90,  50 },
    { 100,  50 },
    { 120,  50 },           // past here: longer field distances
    { 150,  50 },
    { 180,  50 },
    { 240, 60 },
};

#define ROWS (sizeof(ShotTable) / sizeof(ShotTable[0]))

typedef enum { IDLE, RAMPING, SPINNING, READY } WheelState_t;
typedef enum { FEED_IDLE, FEED_WAIT_BALL, FEED_BALL_IN, FEED_FINISH } FeedState_t;

static uint8_t MyPriority;
static WheelState_t wheel = IDLE;
static FeedState_t feed = FEED_IDLE;
static uint8_t currentSpeed = 0;
static uint8_t targetSpeed = 0;
static uint8_t ammo = AMMO_START;

uint8_t Shooter_Ammo(void){ return ammo; }
void Shooter_Reload(void){ ammo = AMMO_START; }

static uint8_t LookupSpeed(uint16_t cm){
    unsigned int i;
    if (cm <= ShotTable[0].cm) return ShotTable[0].speed;
    for (i = 1; i < ROWS; i++) {
        if (cm <= ShotTable[i].cm) {
            const ShotRow_t *a = &ShotTable[i - 1], *b = &ShotTable[i];
            return a->speed + (int)(b->speed - a->speed) * (int)(cm - a->cm) / (int)(b->cm - a->cm);
        }
    }
    return ShotTable[ROWS - 1].speed;
}

static void SetFlywheel(uint8_t speed){
    currentSpeed = speed;
    PWM_SetDutyCycle(SHOOTER_PWM, (unsigned int) speed * MAX_PWM / 100);
}

static void SetLoader(uint8_t speed){
    PWM_SetDutyCycle(LOADER_PWM, (unsigned int) speed * MAX_PWM / 100);
}

static void Reply(ES_EventTyp_t type){
    ES_Event e;
    e.EventType = type;
    e.EventParam = ammo;
    PostRobotHSM(e);
}

uint8_t InitShooterService(uint8_t Priority){
    ES_Event ThisEvent;
    MyPriority = Priority;
    PWM_AddPins(SHOOTER_PWM | LOADER_PWM);
    SetFlywheel(0);
    SetLoader(0);
    ThisEvent.EventType = ES_INIT;
    return ES_PostToService(MyPriority, ThisEvent);
}

uint8_t PostShooterService(ES_Event ThisEvent){
    return ES_PostToService(MyPriority, ThisEvent);
}

ES_Event RunShooterService(ES_Event ThisEvent){
    ES_Event ReturnEvent;
    ReturnEvent.EventType = ES_NO_EVENT;

    switch (ThisEvent.EventType) {
    case SET_SHOT:
    case SET_SPEED: {
        uint8_t speed = (ThisEvent.EventType == SET_SHOT) ? LookupSpeed(ThisEvent.EventParam) : ThisEvent.EventParam;
        uint8_t wasSpinning = (currentSpeed > 0);
        if (speed > 100) speed = 100;
        if (ThisEvent.EventType == SET_SHOT) printf("Shooter: %u cm -> speed %u\r\n", ThisEvent.EventParam, speed);
        if (wheel == READY && speed == currentSpeed) { Reply(SHOOTER_READY); break; }
        targetSpeed = speed;
        if (speed > currentSpeed + RAMP_STEP) {      // speeding up: ramp to avoid a current spike
            SetFlywheel(currentSpeed > RAMP_START ? currentSpeed + RAMP_STEP : RAMP_START);
            wheel = RAMPING;
            ES_Timer_InitTimer(SPINUP_TIMER, RAMP_STEP_MS);
        } else {                                     // small change or slowing down: set it directly
            SetFlywheel(speed);
            wheel = SPINNING;
            ES_Timer_InitTimer(SPINUP_TIMER, wasSpinning ? RESPIN_MS : SPINUP_MS);
        }
        break;
    }

    case FEED_BALL:
        if (ammo == 0) { Reply(FEED_FAILED); break; }
        SetLoader(LOADER_SPEED);
        if (USE_BALL_SENSOR) {
            feed = FEED_WAIT_BALL;
            ES_Timer_InitTimer(FEED_TIMER, FEED_TIMEOUT_MS);
        } else {
            feed = FEED_FINISH;                 // timed feed
            ES_Timer_InitTimer(FEED_TIMER, FEED_PULSE_MS);
        }
        break;

    case BALL_SENSOR:
        if (feed == FEED_WAIT_BALL && ThisEvent.EventParam) {
            feed = FEED_BALL_IN;                // ball arriving
        } else if (feed == FEED_BALL_IN && !ThisEvent.EventParam) {
            SetLoader(0);                       // stop now so the next ball stays held by the wheels
            feed = FEED_FINISH;
            ES_Timer_InitTimer(FEED_TIMER, FEED_AFTER_MS);
        }
        break;

    case SHOOTER_OFF:
        SetFlywheel(0);
        SetLoader(0);
        wheel = IDLE;
        feed = FEED_IDLE;
        ES_Timer_StopTimer(SPINUP_TIMER);
        ES_Timer_StopTimer(FEED_TIMER);
        break;

    case ES_TIMEOUT:
        if (ThisEvent.EventParam == SPINUP_TIMER && wheel == RAMPING) {
            if (currentSpeed + RAMP_STEP >= targetSpeed) {
                SetFlywheel(targetSpeed);            // ramp done: wait SPINUP_MS, then ready
                wheel = SPINNING;
                ES_Timer_InitTimer(SPINUP_TIMER, SPINUP_MS);
            } else {
                SetFlywheel(currentSpeed + RAMP_STEP);
                ES_Timer_InitTimer(SPINUP_TIMER, RAMP_STEP_MS);
            }
        } else if (ThisEvent.EventParam == SPINUP_TIMER && wheel == SPINNING) {
            wheel = READY;
            Reply(SHOOTER_READY);
        } else if (ThisEvent.EventParam == FEED_TIMER) {
            SetLoader(0);
            if (feed == FEED_FINISH) {
                if (ammo) ammo--;
                Reply(BALL_FED);
            } else if (feed != FEED_IDLE) {
                printf("Shooter: no ball passed (empty or jammed)\r\n");
                Reply(FEED_FAILED);
            }
            feed = FEED_IDLE;
        }
        break;

    default:
        break;
    }
    return ReturnEvent;
}
