// Motion.c - gyro turns and stuck checks.
// Heading comes from the ESP32 gyro (Distance.c). If the ESP32 link is down,
// turns fall back to timed turns (MS_PER_DEG).
#include <stdio.h>
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "BOARD.h"
#include "Motion.h"
#include "Motors.h"
#include "Distance.h"
#include "RobotHSM.h"

// TUNE
#define TURN_FAST       85      // turn speed far from the target
#define TURN_SLOW       75      // turn speed near the target (must still move the robot)
#define SLOW_ZONE_X10   DEG(35) // switch to TURN_SLOW inside this many degrees
#define COAST_X10       DEG(7)  // stop this early to allow for coasting (raise if it overshoots, lower if it stops short)
#define KICK_MS         150     // slow fixed-speed turns (scan) start at TURN_FAST this long to get moving
#define MS_PER_DEG      12      // only used if the gyro is missing: ms per degree at TURN_FAST
#define GYRO_FALLBACK   1       // 1 = gyro lost in the middle of a turn: finish the rest by time (MS_PER_DEG). 0 = off
#define LINK_LOST_MS    200     // same as DATA_TIMEOUT_MS in Distance.c: how long the link is quiet before it counts as lost
#define TURN_PRINT      1       // 1 = print how long each gyro turn took (to set MS_PER_DEG)
#define CROSS_IGNORE_MS 1500    // start of the match: ignore ALL tape for this much driving out (start cross)
#define CROSS_REARM_MS  2000    // an evade while still leaving the cross: at least this much ignore after it

// Stuck turning: heading not changing. Back up a little and try again.
#define STALL_MS        800     // heading moved less than STALL_X10 in this long = stuck
#define STALL_X10       DEG(2)
#define TURN_MAX_MS     16000    // safety: a turn this long = stuck too
#define STUCK_BACK_MS   600     // back up this long, then try the turn again
#define STUCK_TRIES     2       // still stuck after this many back-ups: give up (TURN_DONE param 1)

// Stuck driving forward: no laser reading changes
#define STUCK_MS        3000    // no reading changed more than STUCK_CHANGE_MM this long = not moving
#define STUCK_CHANGE_MM 40
#define STUCK_MAX_MM    1500    // only judge by lasers that see something closer than this
#define STUCK_FAR_MM    3000    // Progress_ResetFar (driving off the tape): far walls count too

static uint8_t active = 0;
static uint8_t timed = 0;              // 1 = no gyro, turning by time
static int32_t target = 0;
static int8_t fixedSpeed = 0;          // 0 = normal fast/slow, else constant speed
static uint32_t startMs = 0, timedMs = 0;
static int8_t timedDir = 1;
static uint8_t backing = 0;            // 1 = stuck: backing up before trying again
static uint8_t tries = 0;
static uint32_t backStart;
static int32_t stallHeading;           // heading the last time it really moved
static uint32_t stallMs;               // time it last really moved
static uint32_t turnStartMs;           // TURN_PRINT: when the turn started
static int32_t turnAskX10;             // TURN_PRINT: how far it was asked to turn

int32_t Heading(void){ return Heading_GetX10(); }

static void PostTurnDone(uint8_t timedOut){
    ES_Event e;
    e.EventType = TURN_DONE;
    e.EventParam = timedOut;
    PostRobotHSM(e);
}

// Start (or restart) the stuck timers
static void ResetStall(void){
    startMs = stallMs = ES_Timer_GetTime();
    stallHeading = Heading();
}

// Turn this far by time (no gyro)
static void StartTimed(int32_t deltaX10){
    timed = 1;
    backing = 0;
    startMs = ES_Timer_GetTime();
    timedDir = (deltaX10 >= 0) ? 1 : -1;
    timedMs = (uint32_t)((deltaX10 >= 0 ? deltaX10 : -deltaX10) / 10) * MS_PER_DEG;
    Motors_Set(timedDir * TURN_FAST, -timedDir * TURN_FAST);
}

static void StartTurn(int32_t deltaX10, int8_t speed){
    fixedSpeed = speed;
    active = 1;
    backing = 0;
    tries = 0;
    ResetStall();
    turnStartMs = startMs;
    turnAskX10 = deltaX10;
    if (Distance_DataOK()) {
        timed = 0;
        target = Heading() + deltaX10;
    } else StartTimed(deltaX10);               // no gyro: turn by time
}

void Turn_By(int16_t deg){ StartTurn(DEG(deg), 0); }
void Turn_BySpeed(int16_t deg, int8_t speed) { StartTurn(DEG(deg), speed); }
void Turn_To(int32_t headingX10){
    int32_t d = headingX10 - Heading();
    while (d > DEG(180)) d -= DEG(360);        // take the short way around
    while (d <= -DEG(180)) d += DEG(360);
    StartTurn(d, 0);
}

void Turn_Cancel(void){
    active = 0;
    backing = 0;
    Motors_Stop();
}

uint8_t CheckTurn(void){
    if (!active) return FALSE;
    uint32_t now = ES_Timer_GetTime();

    if (timed) {
        if (now - startMs >= timedMs) { active = 0; Motors_Stop(); PostTurnDone(0); return TRUE; }
        return FALSE;
    }

    if (GYRO_FALLBACK && !Distance_DataOK()) { // gyro lost mid-turn: the heading is stuck, finish the rest by time
        int32_t rest = target - Heading();
        int32_t lost = backing ? 0 : DEG(LINK_LOST_MS / MS_PER_DEG);   // still turned while the link was timing out
        if (rest > lost) rest -= lost;
        else if (rest < -lost) rest += lost;
        else rest = 0;
        printf("Turn: gyro lost, finishing %ld deg by time\r\n", (long)(rest / 10));
        StartTimed(rest);
        return FALSE;
    }

    if (backing) {                             // backed up long enough: turn again
        if (now - backStart >= STUCK_BACK_MS) { backing = 0; ResetStall(); }
        return FALSE;
    }

    int32_t moved = Heading() - stallHeading;
    if (moved > STALL_X10 || moved < -STALL_X10) { stallHeading = Heading(); stallMs = now; }
    if (now - stallMs > STALL_MS || now - startMs > TURN_MAX_MS) {
        if (tries >= STUCK_TRIES) {
            printf("Turn: stuck, giving up\r\n");
            active = 0; Motors_Stop(); PostTurnDone(1);
            return TRUE;
        }
        tries++;
        printf("Turn: stuck, backing up\r\n");
        backing = 1;
        backStart = now;
        Motors_Set(-BACK_SPEED, -BACK_SPEED);
        return FALSE;
    }

    int32_t err = target - Heading();          // + = still need to turn right
    int32_t mag = (err >= 0) ? err : -err;
    if (mag <= COAST_X10) {
        active = 0;
        Motors_Stop();
        if (TURN_PRINT && !fixedSpeed)
            printf("Turn: %ld deg in %lu ms\r\n", (long)(turnAskX10 / 10), (unsigned long)(now - turnStartMs));
        PostTurnDone(0);
        return TRUE;
    }

    int8_t s;
    if (fixedSpeed) s = (now - startMs < KICK_MS) ? TURN_FAST : fixedSpeed;
    else s = (mag > SLOW_ZONE_X10) ? TURN_FAST : TURN_SLOW;
    if (err > 0) Motors_Set(s, -s);            // turn right
    else         Motors_Set(-s, s);            // turn left
    return FALSE;
}

// Stuck driving forward: any laser that sees something should see it get closer (or change)
static uint16_t progMm[3];
static uint32_t progMs;

static uint16_t progMax = STUCK_MAX_MM;    // judge by lasers closer than this

void Progress_ResetFar(void){
    Progress_Reset();
    progMax = STUCK_FAR_MM;
}

void Progress_Reset(void){
    uint8_t i;
    progMax = STUCK_MAX_MM;
    for (i = 0; i < 3; i++) progMm[i] = Laser_GetMM(i);
    progMs = ES_Timer_GetTime();
}

uint8_t Progress_Stuck(void){
    uint8_t i, inRange = 0, moved = 0;
    uint32_t now = ES_Timer_GetTime();
    for (i = 0; i < 3; i++) {
        uint16_t mm = Laser_GetMM(i);
        int32_t change = (int32_t)mm - progMm[i];
        if (mm < progMax) inRange = 1;
        if (change > STUCK_CHANGE_MM || change < -STUCK_CHANGE_MM) { moved = 1; progMm[i] = mm; }
    }
    // no laser data, nothing in range to judge by, or a reading changed: we are fine
    if (!Distance_DataOK() || !inRange || moved) {
        progMs = now;
        return 0;
    }
    return now - progMs > STUCK_MS;
}

// Start-cross window: CROSS_IGNORE_MS of driving out. Paused during an evade, then the rest is used
static uint32_t crossLeft = CROSS_IGNORE_MS;
static uint32_t crossUntil = 0;
static uint8_t crossOn = 0;

void CrossIgnore_Start(void){
    crossUntil = ES_Timer_GetTime() + crossLeft;
    crossOn = 1;
}

void CrossIgnore_Pause(void){
    uint32_t left;
    if (!crossOn) return;
    crossOn = 0;
    if (!CrossIgnore_Active()) { crossLeft = 0; return; }
    left = crossUntil - ES_Timer_GetTime();
    crossLeft = (left > CROSS_REARM_MS) ? left : CROSS_REARM_MS;   // the evade turned us: room to leave the cross again
}

uint8_t CrossIgnore_Active(void){
    return crossLeft && (int32_t)(crossUntil - ES_Timer_GetTime()) > 0;
}