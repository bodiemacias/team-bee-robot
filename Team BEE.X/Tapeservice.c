// TapeService.c - reads the 3 front tape sensors every 5 ms, posts TAPE_SENSOR_TRIPPED to RobotHSM
// whenever the set of sensors on tape changes (param = TAPE_FL / TAPE_FC / TAPE_FR bits). Pins in Pins.h.
#include <stdio.h>
#include "BOARD.h"
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "Pins.h"
#include "TapeService.h"
#include "RobotHSM.h"
#include "EventCheckers.h"

#define TAPE_PERIOD_MS   5
#define TAPE_PRINT       1      // 1 = print the sensors on every change (testing)

static uint8_t MyPriority;
static uint8_t lastRaw = 0;
static uint8_t stable = 0;

// 1 = this sensor is on tape
static uint8_t OnTape(uint8_t port, uint16_t pin){
    uint8_t high = (IO_PortsReadPort(port) & pin) ? 1 : 0;
    return high != TAPE_ACTIVE_LOW;
}

static uint8_t ReadTape(void){
    uint8_t bits = 0;
    if (OnTape(TAPE_FL_PORT, TAPE_FL_PIN)) bits |= TAPE_FL;
    if (TAPE_FC_ANALOG ? Sensors_CenterTape() : OnTape(TAPE_FC_PORT, TAPE_FC_PIN)) bits |= TAPE_FC;
    if (OnTape(TAPE_FR_PORT, TAPE_FR_PIN)) bits |= TAPE_FR;
    return bits;
}

uint8_t Tape_Get(void){ return stable; }

uint8_t InitTapeService(uint8_t Priority){
    ES_Event ThisEvent;
    MyPriority = Priority;
    IO_PortsSetPortInputs(TAPE_FL_PORT, TAPE_FL_PIN);
    IO_PortsSetPortInputs(TAPE_FC_PORT, TAPE_FC_PIN);
    IO_PortsSetPortInputs(TAPE_FR_PORT, TAPE_FR_PIN);
    ES_Timer_InitTimer(TAPE_TIMER, TAPE_PERIOD_MS);
    ThisEvent.EventType = ES_INIT;
    return ES_PostToService(MyPriority, ThisEvent);
}

uint8_t PostTapeService(ES_Event ThisEvent){
    return ES_PostToService(MyPriority, ThisEvent);
}

ES_Event RunTapeService(ES_Event ThisEvent){
    ES_Event ReturnEvent;
    ReturnEvent.EventType = ES_NO_EVENT;

    if (ThisEvent.EventType == ES_TIMEOUT && ThisEvent.EventParam == TAPE_TIMER) {
        uint8_t raw = ReadTape();
        if (raw == lastRaw && raw != stable) {     // debounce: two matching reads
            ES_Event e;
            stable = raw;
            if (TAPE_PRINT) printf("TAPE L=%d C=%d R=%d\r\n",
                                   (stable & TAPE_FL) ? 1 : 0, (stable & TAPE_FC) ? 1 : 0, (stable & TAPE_FR) ? 1 : 0);
            e.EventType = TAPE_SENSOR_TRIPPED;
            e.EventParam = stable;
            PostRobotHSM(e);
        }
        lastRaw = raw;
        ES_Timer_InitTimer(TAPE_TIMER, TAPE_PERIOD_MS);
    }
    return ReturnEvent;
}