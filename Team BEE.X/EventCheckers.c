// EventCheckers.c - detector inputs -> events. Pins and USE_xx switches are in Pins.h.
// A change only counts once it has held for the debounce time (filters noise and
// short flashes, e.g. phone IR in the audience).
#include <stdio.h>
#include "BOARD.h"
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "Pins.h"
#include "EventCheckers.h"
#include "RobotHSM.h"
#include "ShooterService.h"
#include "Distance.h"
#include "AD.h"

// TUNE
#define BEACON_DEBOUNCE_MS  30     // opponent detector
#define OPP_RECENT_MS       500    // beacon seen this recently counts as seeing it now
#define BALL_DEBOUNCE_MS    3      // ball sensor (a ball passes quickly)
#define OPP_PRINT           1      // 1 = print the opponent detector 4 times a second (when USE_OPP is 1)
#define BANNER_PRINT        1      // 1 = print the banner sensor when it changes
#define BANNER_EITHER       1      // USE_BANNER2: 1 = either banner sensor counts (the right laser checks for the tower). 0 = both
#define TW_ON_BELOW         700    // track wire A/D (0-1023 = 0-3.3 V) below this (not high) = wire on (output LOW = on)
#define TW_RECENT_MS        300    // track wire on this recently still counts (coil and banner sensor not side by side)
#define TW_PRINT            0      // 1 = print the raw track wire A/D 4 times a second
#define ANALOG_PRINT        1      // 1 = print the raw A/D of the analog center tape and banner sensors 4 times a second
#define BANNER_DEAD_AD      0     // analog banner reads under this = the sensor has no power (reads about 25), not a banner. 0 = off
#define LASER_NEAR_MM       100    // any laser closer than this (4 in) = like a bump, off the tape
#define LASER_NEAR_MS       60     // must hold this long (about 2 readings)

typedef struct {
    uint8_t stable;        // reported value
    uint8_t raw;           // latest raw reading
    uint32_t since;        // time raw last changed
} Deb_t;

static Deb_t opp = {0}, ball = {0};
static uint8_t oppEverSeen = 0;
static uint32_t oppOffMs;          // when the beacon last went off
static uint32_t oppOnMs;           // when the beacon last came on
static Deb_t lzr[3] = {{0}};       // LASER_L, LASER_C, LASER_R
static uint8_t twOn = 0;           // track wire (no debounce)
static uint8_t twEverOn = 0;
static uint32_t twOffMs;           // when the track wire last went off
static uint8_t adOn = 0;           // A/D running
static uint8_t centerAd = 0;       // analog center tape sensor: last answer
static uint8_t bannerAd = 0;       // analog banner sensor: last answer

static uint8_t Read(uint8_t port, uint16_t pin, uint8_t activeHigh){
    uint8_t high = (IO_PortsReadPort(port) & pin) ? 1 : 0;
    return (high == activeHigh);
}

// Returns TRUE when the stable value changes
static uint8_t Debounce(Deb_t *d, uint8_t now, uint16_t ms){
    uint32_t t = ES_Timer_GetTime();
    if (now != d->raw) { d->raw = now; d->since = t; }
    if (d->raw != d->stable && (t - d->since) >= ms) { d->stable = d->raw; return TRUE; }
    return FALSE;
}

// Analog sensor with a gap between on and off (stops flicker): past on = 1, past off the other way = 0,
// in between keeps the last answer. on above off: the reading goes up when it sees it. on below off: goes down
static uint8_t Band(unsigned int v, unsigned int on, unsigned int off, uint8_t *state){
    if (!adOn || v > 1023) { *state = 0; return 0; }   // A/D not running yet
    if (on > off) {
        if (v >= on) *state = 1;
        else if (v <= off) *state = 0;
    } else {
        if (v <= on) *state = 1;
        else if (v >= off) *state = 0;
    }
    return *state;
}

static void Post(ES_EventTyp_t type, uint16_t param){
    ES_Event e;
    e.EventType = type;
    e.EventParam = param;
    PostRobotHSM(e);
}

void Sensors_Init(void){
    if (USE_OPP && OPP_DIGITAL) IO_PortsSetPortInputs(OPP_PORT, OPP_PIN);
    if (USE_TRACKWIRE || (USE_OPP && !OPP_DIGITAL) || TAPE_FC_ANALOG || (USE_BANNER && BANNER_ANALOG)) {
        AD_Init();
        adOn = 1;
    }
    if (USE_OPP && !OPP_DIGITAL) AD_AddPins(OPP_AD_PIN);      // analog opponent detector
    if (USE_TRACKWIRE) AD_AddPins(TW_AD_PIN);
    if (TAPE_FC_ANALOG) AD_AddPins(TAPE_FC_AD);              // analog center tape sensor
    if (USE_BANNER && BANNER_ANALOG) AD_AddPins(BANNER_AD);  // analog banner sensor
    IO_PortsSetPortInputs(BALL_PORT, BALL_PIN);
    IO_PortsSetPortInputs(BANNER_PORT, BANNER_PIN);
    if (USE_BANNER2) IO_PortsSetPortInputs(BANNER2_PORT, BANNER2_PIN);
}

// Reads the ESP32 bytes. No event: states read Sensors_LaserNear() on their ticks.
uint8_t CheckDistance(void){
    uint8_t i;
    Distance_Update();
    for (i = 0; i < 3; i++) Debounce(&lzr[i], Laser_GetMM(i) < LASER_NEAR_MM, LASER_NEAR_MS);
    if (BANNER_PRINT && USE_BANNER) {
        static uint8_t lastBanner = 2;
        uint8_t b = Sensors_Banner();
        if (b != lastBanner) { lastBanner = b; printf("banner: %u\r\n", b); }
    }
    if (ANALOG_PRINT && (TAPE_FC_ANALOG || BANNER_ANALOG)) {
        static uint32_t lastAd = 0;
        if (ES_Timer_GetTime() - lastAd >= 250) {
            lastAd = ES_Timer_GetTime();
            printf("A/D center=%u banner=%u\r\n", TAPE_FC_ANALOG ? AD_ReadADPin(TAPE_FC_AD) : 0,
                   BANNER_ANALOG ? AD_ReadADPin(BANNER_AD) : 0);
        }
    }
#if DEBUG_SENSORS
    static uint32_t lastPrint = 0;
    if (ES_Timer_GetTime() - lastPrint >= 250) {
        lastPrint = ES_Timer_GetTime();
        printf("L=%u C=%u R=%u mm  H=%ld  OK=%u\r\n",
                              Laser_GetMM(LASER_L), Laser_GetMM(LASER_C), LASER_R_AHEAD ? Laser_GetMM(LASER_R) : Laser_SideMM(),
               (long)Heading_GetX10(), Distance_DataOK());
    }
#endif
    return FALSE;
}

// 2 kHz opponent beacon (USE_OPP, OPP_DIGITAL in Pins.h)
uint8_t CheckOppBeacon(void){
    static uint8_t seen = 0;
    static uint32_t lastPrint = 0;
    unsigned int v = 0;
    if (!USE_OPP) seen = 0;
    else if (OPP_DIGITAL) seen = Read(OPP_PORT, OPP_PIN, OPP_ACTIVE_HIGH);
    else {
        v = AD_ReadADPin(OPP_AD_PIN);                    // lower = stronger beacon
        if (v < OPP_SEEN_BELOW) seen = 1;
        else if (v > OPP_CLEAR_ABOVE) seen = 0;
    }
    if (USE_OPP && OPP_PRINT && ES_Timer_GetTime() - lastPrint >= 250) {
        lastPrint = ES_Timer_GetTime();
        if (OPP_DIGITAL) printf("OPP = %u\r\n", seen);
        else printf("OPP A/D = %u\r\n", v);
    }
    if (!Debounce(&opp, seen, BEACON_DEBOUNCE_MS)) return FALSE;
    if (opp.stable) { oppEverSeen = 1; oppOnMs = ES_Timer_GetTime(); }
    else oppOffMs = ES_Timer_GetTime();
    Post(OPP_BEACON, opp.stable);
    return TRUE;
}

// Track wire (USE_TRACKWIRE). No event: the banner check asks Sensors_TrackWireSeen()
uint8_t CheckTrackWire(void){
    static uint32_t lastPrint = 0;
    unsigned int w;
    uint8_t on;
    if (!USE_TRACKWIRE) return FALSE;
    w = AD_ReadADPin(TW_AD_PIN);
    on = (w < TW_ON_BELOW);                         // output is LOW when the detector sees the wire
    if (TW_PRINT && ES_Timer_GetTime() - lastPrint >= 250) {
        lastPrint = ES_Timer_GetTime();
        printf("TW A/D = %u\r\n", w);
    }
    if (on != twOn) {
        twOn = on;
        if (on) twEverOn = 1;
        else twOffMs = ES_Timer_GetTime();
    }
    return FALSE;
}

uint8_t CheckBallSensor(void){
    uint8_t now = USE_BALL_SENSOR ? Read(BALL_PORT, BALL_PIN, BALL_ACTIVE_HIGH) : 0;
    if (!Debounce(&ball, now, BALL_DEBOUNCE_MS)) return FALSE;
    ES_Event e;
    e.EventType = BALL_SENSOR;
    e.EventParam = ball.stable;
    PostShooterService(e);
    return TRUE;
}

uint8_t Sensors_Opp(void){ return opp.stable; }

uint8_t Sensors_OppSeen(void){
    return opp.stable || (oppEverSeen && ES_Timer_GetTime() - oppOffMs < OPP_RECENT_MS);
}
// How long the beacon has been on without a break (0 = off now)
uint32_t Sensors_OppOnMs(void){
    return opp.stable ? ES_Timer_GetTime() - oppOnMs : 0;
}
uint8_t Sensors_Ball(void){ return ball.stable; }

uint8_t Sensors_TrackWireSeen(void){
    return twOn || (twEverOn && ES_Timer_GetTime() - twOffMs < TW_RECENT_MS);
}

// Banner: the top sensor, with USE_BANNER2 also the one under it (either one, or both: BANNER_EITHER)
uint8_t Sensors_Banner(void){
    uint8_t top, low;
    if (!USE_BANNER) return 0;
    if (BANNER_ANALOG) {
        unsigned int v = AD_ReadADPin(BANNER_AD);
        if (adOn && v < BANNER_DEAD_AD) { bannerAd = 0; top = 0; }   // no power to the sensor: not a banner
        else top = Band(v, BANNER_ON, BANNER_OFF, &bannerAd);
    } else top = Read(BANNER_PORT, BANNER_PIN, BANNER_ACTIVE_HIGH);
    if (!USE_BANNER2) return top;
    low = Read(BANNER2_PORT, BANNER2_PIN, BANNER_ACTIVE_HIGH);
    return BANNER_EITHER ? (top || low) : (top && low);
}

// Center tape sensor on the A/D (TAPE_FC_ANALOG): 1 = on tape
uint8_t Sensors_CenterTape(void){
    return Band(AD_ReadADPin(TAPE_FC_AD), TAPE_FC_ON, TAPE_FC_OFF, &centerAd);
}

uint8_t Sensors_LaserNear(void){
    return (lzr[LASER_L].stable ? NEAR_L : 0) | (lzr[LASER_C].stable ? NEAR_C : 0) |
           (lzr[LASER_R].stable ? NEAR_R : 0);
}