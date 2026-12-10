// BumperService.c - reads the bumpers every 5 ms. Posts BUMPER_PRESSED to RobotHSM
// (USE_FRONT_BUMPER: the one front bumper reads as BUMP_FL, so BUMP_FRONT_MASK sees it)
// when a bumper is newly pressed (param = BUMP_xx bits of the new ones). Releases post nothing.
// Bumpers_Get() gives everything pressed right now. Pins in Pins.h.
#include <stdio.h>
#include "BOARD.h"
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "Pins.h"
#include "BumperService.h"
#include "RobotHSM.h"

#define BUMPER_PERIOD_MS 5
#define BUMP_HOLD_READS  6     // reads in a row that must match (6 x 5 ms = 30 ms). Raise if noise still gets through
#define BUMP_PRINT       1     // 1 = print bumper bits when they change

static const uint8_t  BumperPorts[NUM_BUMPERS] = BUMPER_PORTS;
static const uint16_t BumperPins[NUM_BUMPERS]  = BUMPER_PINS;

static uint8_t MyPriority;
static uint8_t lastRaw = 0;       // last raw reading
static uint8_t sameCount = 0;     // reads in a row equal to lastRaw
static uint8_t stable = 0;        // debounced value

static uint8_t ReadBumpers(void){
    uint8_t bits = 0;
    int i;
    if (USE_FRONT_BUMPER) {                                   // one front bumper
        uint8_t high = (IO_PortsReadPort(FRONT_BUMP_PORT) & FRONT_BUMP_PIN) ? 1 : 0;
        if (high != BUMP_ACTIVE_LOW) bits |= BUMP_FL;
    }
    if (!USE_BUMPERS) return bits;
    for (i = 0; i < NUM_BUMPERS; i++) {
        uint8_t high = (IO_PortsReadPort(BumperPorts[i]) & BumperPins[i]) ? 1 : 0;
        if (high != BUMP_ACTIVE_LOW) bits |= (1 << i);      // pressed
    }
    return bits;
}

uint8_t Bumpers_Get(void){ return stable; }

uint8_t InitBumperService(uint8_t Priority){
    ES_Event ThisEvent;
    int i;
    MyPriority = Priority;
    if (USE_FRONT_BUMPER) IO_PortsSetPortInputs(FRONT_BUMP_PORT, FRONT_BUMP_PIN);
    if (USE_BUMPERS)
        for (i = 0; i < NUM_BUMPERS; i++) IO_PortsSetPortInputs(BumperPorts[i], BumperPins[i]);
    ES_Timer_InitTimer(BUMPER_TIMER, BUMPER_PERIOD_MS);
    ThisEvent.EventType = ES_INIT;
    return ES_PostToService(MyPriority, ThisEvent);
}

uint8_t PostBumperService(ES_Event ThisEvent){
    return ES_PostToService(MyPriority, ThisEvent);
}

ES_Event RunBumperService(ES_Event ThisEvent){
    ES_Event ReturnEvent;
    ReturnEvent.EventType = ES_NO_EVENT;

    if (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == BUMPER_TIMER) {
        uint8_t raw = ReadBumpers();
        if (raw == lastRaw) { if (sameCount < 255) sameCount++; }
        else sameCount = 0;
        if (sameCount >= BUMP_HOLD_READS && raw != stable) {     // held long enough
            uint8_t newlyPressed = raw & ~stable;
            stable = raw;
            if (BUMP_PRINT && USE_BUMPERS) printf("BUMP FL=%u FR=%u BL=%u BR=%u\r\n",
                                   (raw & BUMP_FL) ? 1 : 0, (raw & BUMP_FR) ? 1 : 0,
                                   (raw & BUMP_BL) ? 1 : 0, (raw & BUMP_BR) ? 1 : 0);
            else if (BUMP_PRINT) printf("BUMP front=%u\r\n", (raw & BUMP_FL) ? 1 : 0);
            if (newlyPressed) {
                ES_Event e;
                e.EventType = BUMPER_PRESSED;
                e.EventParam = newlyPressed;
                PostRobotHSM(e);
            }
        }
        lastRaw = raw;
        ES_Timer_InitTimer(BUMPER_TIMER, BUMPER_PERIOD_MS);
    }
    return ReturnEvent;
}