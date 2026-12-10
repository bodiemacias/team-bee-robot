#ifndef EVENTCHECKERS_H
#define EVENTCHECKERS_H

#include <stdint.h>

void    Sensors_Init(void);       // call once at startup

// Event checkers (EVENT_CHECK_LIST in ES_Configure.h)
uint8_t CheckDistance(void);      // reads the ESP32 bytes, keeps the laser-near flags up to date
uint8_t CheckTurn(void);          // in Motion.c: posts TURN_DONE
uint8_t CheckOppBeacon(void);     // posts OPP_BEACON (1/0) on a debounced change (USE_OPP in Pins.h)
uint8_t CheckBallSensor(void);    // posts BALL_SENSOR (1/0) to ShooterService
uint8_t CheckTrackWire(void);     // keeps the track wire up to date (no event, USE_TRACKWIRE in Pins.h)

// Current values, for states that need to look instead of wait
uint8_t Sensors_Opp(void);        // beacon seen now
uint8_t Sensors_OppSeen(void);    // beacon seen now or in the last OPP_RECENT_MS
uint32_t Sensors_OppOnMs(void);   // how long the beacon has been on without a break (0 = off now)
uint8_t Sensors_Ball(void);
uint8_t Sensors_LaserNear(void);  // NEAR_L | NEAR_C | NEAR_R: laser under LASER_NEAR_MM (4 in)
uint8_t Sensors_Banner(void);     // 1 = banner sensor sees the banner (raw, no debounce)
uint8_t Sensors_TrackWireSeen(void);   // track wire on now or in the last TW_RECENT_MS
uint8_t Sensors_CenterTape(void);      // analog center tape sensor (TAPE_FC_ANALOG): 1 = on tape

// Sensors_LaserNear bits
#define NEAR_L  0x01
#define NEAR_C  0x02
#define NEAR_R  0x04

#endif