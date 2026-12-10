// RobotHSM.c - top level. Keeps the score and decides what to do next.
//
//   (START_SCAN 1: spin in place first, shoot the beacon from there, then face the start heading again)
//   DRIVE_OUT -> RIDE_EDGE, stop at each banner (TOWER_SHOT) until TOWERS_GOAL
//   -> RIDE_EDGE to corner CENTER_CORNER -> TO_CENTER (the cross) -> BOXES (laser scan, shoot)
//   -> RELOCATE -> BOXES ... until OBSTACLES_GOAL obstacles are shot or out of balls -> DONE
//   Obstacles: on the tape the edge sub goes around it in steps,
//     off the tape a laser under 4 in (or being stuck) -> LASER_EVADE -> back
//     USE_OPP 1: shoot it first only if the beacon sees it (the opponent). USE_OPP 0: shoot every one
// Sub-HSMs run first; whatever they don't consume comes back up here.
#include <stdio.h>
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "BOARD.h"
#include "Pins.h"
#include "RobotHSM.h"
#include "Motors.h"
#include "Motion.h"
#include "Distance.h"
#include "EventCheckers.h"
#include "ShooterService.h"
#include "ShootSubHSM.h"
#include "BoxSubHSM.h"
#include "HuntSubHSM.h"
#include "EdgeSubHSM.h"
#include "LaserEvadeSubHSM.h"
#include "Tapeservice.h"
#include "serial.h"
#if USE_BUMPERS
#include "EvadeSubHSM.h"
#endif

// TEST MODE
// 0 = full match. Anything else runs one piece, then stops (DONE). Robot placement:
//   1  turns TEST_TURN_DEG right, left, right... prints asked vs. got (tune Motion.c)
//   4  ride the edge to a tower and shoot it (place it on the tape). A box on the tape tests going around
//   5  shooting speeds, typed in the serial terminal: a number + Enter = flywheel speed,
//      f = fire one ball, + / - = speed up / down 1, o = flywheel off, r = reset the ball count
//   8  shooting table check: point the front laser at a target, type f: it measures the distance,
//      turns the shooter to it, fires one ball at the ShotTable speed, turns back. r = reset the ball count
//   7  don't move (use with DEBUG_SENSORS in Pins.h to check the ESP32 link)
//   12 laser scan, shoot the closest box on the field, stop (place it at the center)
//   13 no tape: drive straight, go around boxes the way it does on the tape (test at home)
//   14 no tape: drive straight, lasers are the bumpers: back up, turn until clear, go on (test at home)
#define TEST_MODE       0
#define TEST_TURN_DEG   90
#define TEST_SPEED      50      // test 5: flywheel speed to start at

// TUNE
#define START_SCAN      0       // 1 = at the start: spin in place, shoot where the beacon is (never drives), then drive out. Needs USE_OPP 1
#define TOWERS_GOAL     3       // banner stops (3: one is the whiteboard reflection)
#define HUNT_OPP        1       // USE_OPP 1, after the towers: spin until the beacon, drive at it, shoot it up close.
                                //   0 = the laser scan (only boxes the beacon saw)
#define SPAM_AT_END     1       // HUNT_OPP: after the towers, go to the opponent and fire every ball left
                                //   (even if it was already shot: in case some jam). 0 = stop once OPP_GOAL is met
#define OPP_GOAL        1       // USE_OPP 1: beacon targets to shoot (OBSTACLE_BALLS each), then stop shooting
#define OBSTACLES_GOAL  2       // USE_OPP 0: no beacon, shoot this many obstacles (one of the two is the opponent)
#define SAME_OBSTACLE_MS 4000   // USE_OPP 0: met something this soon after getting away from one: same one, don't shoot
#define OBSTACLE_BEACON_MS 300  // USE_OPP 1: shoot a box on the tape only if the beacon has been on this long without a break
                                //   (a flicker or a quick glimpse of a far beacon doesn't count). 0 = any recent glimpse
#define CENTER_CORNER   3       // after the towers: go to the cross at this corner (1 = next one)
#define CENTER_TURN_DEG -45     // at the corner: turn from the new strip toward the cross
#define RELOCATE_MS     1600     // after a scan: drive away from the first box this long, then scan again
#define RELOCATE_TAPE_MS 1400    // relocating: ignore tape this long (leaving the cross), then tape = stop
#define RELOCATE_BACK_MS 600    // relocating hit the edge tape: back off it this long, then scan
#define CENTER_IGNORE_MS 1400    // driving to the cross: ignore tape this long (leaving the edge tape)
#define CENTER_MAX_MS   7000    // never saw the cross: stop and scan anyway
#define TOWER_BALLS     1       // banner stop: balls per tower
#define TOWER_CM        30      // banner stop: shot distance (robot center to tower)
#define TOWER_SETTLE_MS 500     // banner stop: wait this long for the robot to stop rolling
#define TOWER_BACKUP_MS 3800     // banner stop: then back up this long (it coasts past the banner). 0 = off
#define TOWER_BACKUP_SPEED 75
#define BANNER_ALIGN    1       // banner stop: square up on the tape (one wheel at a time) before backing up. 0 = off
#define ALIGN_SPEED     75      // one wheel, like the follower's search
#define ALIGN_MAX_MS    1600     // give up squaring up (or straightening) after this long
#define BANNER_GYRO     0       // banner stop: then straighten to the tape's heading, one wheel at a time. 0 = off
#define GYRO_OK_X10     15      // this close to the tape's heading = straight (x10: 15 = 1.5 deg)
#define GYRO_MAX_DEG    20      // more off than this: something else is wrong, don't straighten
#define BANNER_BRAKE_MS 80      // banner stop: reverse this long first to stop rolling forward (0 = just coast). Raise if it still rolls far
#define BANNER_CENTER   1       // 1 = banner stop: back up slowly until the banner goes off (its first edge), shoot there.
                                //     Never seen backing up = fake, no shot. 0 = the timed back up above
#define BANNER_SPEED    75      // backing up over the banner. Must really move the robot
#define BANNER_ON_TICKS 2       // banner on / off this many ticks in a row (20 ms each) counts
#define BANNER_MAX_MS   1200     // backing up gives up after this long (it drives blind, so keep it short)
#define TW_CHECK_MS     200     // banner stop: stopped this long, then the track wire must be on to fire (USE_TRACKWIRE)
#define BANNER_SHIFT_MS -130       // then drive this long at BANNER_SPEED to line the shooter up with the hole:
                                //   + = forward (ball lands behind the hole), - = back (ball lands ahead of it)
#define PRESPIN         0       // 1 = spin the flywheel while riding to the tower. 0 = start it after stopping
#define WAIT_MAX_MS     15000   // start anyway if the ESP32 never answers (timed turns)
#define DRIVE_SPEED     85      // DRIVE_OUT / TO_CENTER / RELOCATE speed
#define DRIVE_MAX_MS    20000   // DRIVE_OUT gives up, turns GIVE_UP_TURN_DEG, tries again
#define START_TURN_DEG  0       // first drive out: turn this much first (0 = no turn)
#define GIVE_UP_TURN_DEG 90     // drive out found no tape: turn this much and try again
#define SAFE_GIVE_UP    1       // gave up on the tape: turn to face into the field before driving to tape again. 0 = drive the way it faces
#define GIVE_UP_FACE_DEG (-135) // that heading, from the strip: -90 = straight into the field, -135 = into the field and back (away from a corner ahead)
#define CONTACT_GAP_MS  200     // drive out: no tape this long = the tape we touched is behind us
#define ALONG_MS        300     // drive out: only the center sensor on the tape this long = driving along a line
#define TICK_MS         20

typedef enum {
    InitPState, WAIT_SENSORS, DRIVE_OUT, RIDE_EDGE, TOWER_SHOT, TO_CENTER, BOXES, RELOCATE,
    LASER_EVADE, EVADE, DONE, TEST_TURN, TEST_ROAM, TEST_SPEEDS, TEST_TABLE
} RobotState_t;

static const char *StateNames[] = {
    "InitPState", "WAIT_SENSORS", "DRIVE_OUT", "RIDE_EDGE", "TOWER_SHOT", "TO_CENTER", "BOXES", "RELOCATE",
    "LASER_EVADE", "EVADE", "DONE", "TEST_TURN", "TEST_ROAM", "TEST_SPEEDS", "TEST_TABLE"
};

static RobotState_t CurrentState = InitPState;
static RobotState_t returnState = DRIVE_OUT;      // where an evade goes back to
static uint8_t MyPriority;

// score
static uint8_t towersDone = 0;
static uint8_t obstaclesShot = 0;
static uint8_t metObstacle = 0;      // 1 = we have gotten away from an obstacle before
static uint32_t lastObstacleMs;      // last time we got away from one

static uint8_t edgeMode;
static uint32_t matchStart;
static int32_t testStart;
static int8_t testSign = 1;
static uint8_t testSpeed;            // test 5: flywheel speed
static uint16_t typed;               // test 5: number being typed
static uint8_t typing;
static uint8_t wheelReady;           // test 5: flywheel up to speed
static uint8_t tablePhase;           // test 8: 0 waiting for f, 1 turning, 2 shooting, 3 turning back
static uint16_t tableCm;
static int32_t tableHeading;
static int16_t driveTurnDeg = START_TURN_DEG;   // DRIVE_OUT: turn this much before driving
static uint8_t drivePhase;           // DRIVE_OUT / TO_CENTER / RELOCATE: 0 turning, 1 driving
static uint32_t legStart;            // when driving started
static uint8_t tsPhase;              // TOWER_SHOT: 0 settle, 1 back up, 2 shoot, 3 back up over the banner, 6 shift, 7 brake,
                                     //   8 track wire check, 9 square up on the tape, 10 straighten (gyro)
static uint32_t alignStart;          // TOWER_SHOT: when squaring up started
static int32_t alignTarget;          // TOWER_SHOT: the tape's heading
static int8_t alignSign;             // TOWER_SHOT: +1 turning right, -1 left
static uint8_t bOn, bOff;            // TOWER_SHOT: banner on / off this many ticks in a row
static uint8_t bSeen;                // TOWER_SHOT: this pass saw the banner come on
static uint32_t bPassMs;             // TOWER_SHOT: when backing up started
static uint8_t evadeSaw;             // LASER_EVADE: 1 = a laser saw it, 0 = stuck
static uint8_t relocBack;            // RELOCATE: 1 = backing off the edge tape
static uint8_t contactBits;          // DRIVE_OUT: front sensors that touched the tape under us
static uint8_t alongLine;            // DRIVE_OUT: we are driving along the tape under us (a cross arm)
static uint32_t centerSince;         // DRIVE_OUT: when only the center sensor came on (0 = not now)
static uint32_t lastOnTapeMs;
static uint8_t movesFromCross = 255; // relocates since scanning at the cross (255 = not near it)
static int32_t firstShot;            // heading of the first box fired at
static uint8_t haveFirstShot = 0;
static uint8_t startScanning = 0;    // 1 = BOXES is the start scan
static int32_t startHeading;         // heading when the match started

#if USE_BUMPERS
static uint8_t lastBump = 0;
uint8_t RobotHSM_LastBump(void){ return lastBump; }
#endif

static uint8_t ShotGoal(void){ return USE_OPP ? OPP_GOAL : OBSTACLES_GOAL; }
static uint8_t TowersNeeded(void){ return towersDone < TOWERS_GOAL; }

// Gave up on the tape: how far to turn so it faces into the field (GIVE_UP_FACE_DEG from the strip)
static int16_t FieldTurnDeg(void){
    int32_t d = Edge_StripHeading() + DEG(GIVE_UP_FACE_DEG) - Heading();
    while (d > DEG(180)) d -= DEG(360);
    while (d <= -DEG(180)) d += DEG(360);
    printf("Gave up on the tape: turning %ld deg to face the field\r\n", (long)(d / 10));
    return (int16_t)(d / 10);
}
static uint8_t ObstaclesNeeded(void){ return obstaclesShot < ShotGoal() && Shooter_Ammo() > 0; }

// After the towers: go (on) for the opponent? SPAM_AT_END: as long as balls are left
static uint8_t EndHuntNeeded(void){
    if (ObstaclesNeeded()) return 1;
    return SPAM_AT_END && USE_OPP && HUNT_OPP && !TowersNeeded() && Shooter_Ammo() > 0;
}

// Shoot the obstacle we just met (we are facing it)? Only if balls are left over for the towers
uint8_t Robot_ShootObstacle(void){
    uint8_t towersLeft = TowersNeeded() ? TOWERS_GOAL - towersDone : 0;
    if (obstaclesShot >= ShotGoal()) return FALSE;
    if (Shooter_Ammo() < OBSTACLE_BALLS + towersLeft) return FALSE;
    if (USE_OPP) {                                       // beacon: only the opponent
        uint32_t onMs = Sensors_OppOnMs();
        if (!OBSTACLE_BEACON_MS) return Sensors_OppSeen();
        printf("Beacon on %lu ms: %s\r\n", (unsigned long)onMs, onMs >= OBSTACLE_BEACON_MS ? "shoot" : "no beacon, don't shoot");
        return onMs >= OBSTACLE_BEACON_MS;
    }
    if (metObstacle && ES_Timer_GetTime() - lastObstacleMs < SAME_OBSTACLE_MS) return FALSE;   // probably the same one
    return TRUE;
}

void Robot_ObstacleDone(void){
    metObstacle = 1;
    lastObstacleMs = ES_Timer_GetTime();
}

void Robot_ObstacleShot(uint8_t fired){
    if (!fired) return;
    obstaclesShot++;
    printf("Obstacles shot: %u/%u, %u balls left\r\n", obstaclesShot, ShotGoal(), Shooter_Ammo());
}

// Start the flywheel early so it's ready when the robot stops
static void SpinUp(uint16_t cm){
    ES_Event e;
    e.EventType = SET_SHOT;
    e.EventParam = cm;
    PostShooterService(e);
}

static void ShooterOff(void){
    ES_Event e;
    e.EventType = SHOOTER_OFF;
    e.EventParam = 0;
    PostShooterService(e);
}

static void ToShooter(ES_EventTyp_t type, uint16_t param){
    ES_Event e;
    e.EventType = type;
    e.EventParam = param;
    PostShooterService(e);
}

// Test 5: new flywheel speed
static void TestSpeed(int16_t speed){
    if (speed < 0) speed = 0;
    if (speed > 100) speed = 100;
    testSpeed = speed;
    wheelReady = 0;
    printf("Speed %u, spinning up...\r\n", testSpeed);
    ToShooter(SET_SPEED, testSpeed);
}

// Test 5: one key from the serial terminal
static void TestSpeedKey(char c){
    if (c >= '0' && c <= '9') {
        if (typed < 100) typed = typed * 10 + (c - '0');
        typing = 1;
    } else if (c == '\r' || c == '\n') {
        if (typing) TestSpeed(typed);
        typed = 0;
        typing = 0;
    } else if (c == '+') TestSpeed(testSpeed + 1);
    else if (c == '-') TestSpeed(testSpeed - 1);
    else if (c == 'o') { ShooterOff(); wheelReady = 0; printf("Flywheel off. Type a speed + Enter to start it\r\n"); }
    else if (c == 'r') { Shooter_Reload(); printf("Ball count reset to %u\r\n", Shooter_Ammo()); }
    else if (c == 'f') {
        if (wheelReady) ToShooter(FEED_BALL, 0);
        else printf("Not up to speed yet\r\n");
    }
}

// Banner stop: back up slowly, looking at the banner sensor
static void BannerBack(void){
    bOn = bOff = 0;
    bSeen = 0;
    bPassMs = ES_Timer_GetTime();
    Motors_Set(-BANNER_SPEED, -BANNER_SPEED);
    ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
}

// Banner stop: straighten to the tape's heading (BANNER_GYRO), then back up over the banner
static void TowerStraighten(void){
    int32_t err;
    Motors_Stop();
    if (BANNER_GYRO && Distance_DataOK() && Edge_TapeHeading(&alignTarget)) {   // no ESP32 data: no gyro
        err = alignTarget - Heading();
        if (err > DEG(GYRO_MAX_DEG) || err < -DEG(GYRO_MAX_DEG)) {
            printf("Tower: %ld deg off the tape, not straightening\r\n", (long)(err / 10));
        } else if (err > GYRO_OK_X10 || err < -GYRO_OK_X10) {
            printf("Tower: straightening %ld deg\r\n", (long)(err / 10));
            alignSign = (err > 0) ? 1 : -1;
            alignStart = ES_Timer_GetTime();
            tsPhase = 10;
            ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
            return;
        }
    }
    tsPhase = 3;
    BannerBack();
}

// Banner stop: at the shooting spot. Stop, then check the track wire before firing
static void TowerCheck(void){
    Motors_Stop();
    tsPhase = 8;
    ES_Timer_InitTimer(TOP_TIMER, TW_CHECK_MS);
}

// Banner stop: at the banner edge. Shift the shooter to the hole first, if set
static void BannerShoot(void){
    Motors_Stop();
    ES_Timer_StopTimer(TICK_TIMER);
    if (BANNER_SHIFT_MS) {
        int8_t dir = (BANNER_SHIFT_MS > 0) ? 1 : -1;
        tsPhase = 6;
        Motors_Set(dir * BANNER_SPEED, dir * BANNER_SPEED);
        ES_Timer_InitTimer(TOP_TIMER, (BANNER_SHIFT_MS > 0) ? BANNER_SHIFT_MS : -BANNER_SHIFT_MS);
    } else {
        TowerCheck();
    }
}

// First state after the sensors are up
static RobotState_t FirstState(void){
    switch (TEST_MODE) {
    case 1:  return TEST_TURN;
    case 4:  edgeMode = EDGE_RESUME; return RIDE_EDGE;
    case 5:  return TEST_SPEEDS;
    case 7:  return DONE;
    case 8:  return TEST_TABLE;
    case 12: return BOXES;
    case 13: edgeMode = EDGE_NO_TAPE; return RIDE_EDGE;
    case 14: return TEST_ROAM;
    default:                                    // 0 = match
        if (START_SCAN && USE_OPP) { startScanning = 1; return BOXES; }
        return DRIVE_OUT;
    }
}

// Towers done: ride to the corner, then to the cross to scan (only if obstacles are left to shoot)
static RobotState_t AfterTowers(void){
    if (TEST_MODE || !EndHuntNeeded()) return DONE;
    edgeMode = EDGE_RESUME;
    Edge_SetCornerStop(CENTER_CORNER);
    return RIDE_EDGE;
}

// Where to go after an evade
static RobotState_t AfterEvade(void){
    if (returnState == DRIVE_OUT || returnState == TEST_ROAM) return returnState;
    return EndHuntNeeded() ? BOXES : DONE;       // TO_CENTER / RELOCATE: scan from here
}

// Driving forward off the tape: the lasers are the bumpers
static uint8_t OffTapeDriving(void){
    return drivePhase == 1 && (CurrentState == DRIVE_OUT || CurrentState == TO_CENTER ||
                               CurrentState == RELOCATE || CurrentState == TEST_ROAM);
}

static void StartDriving(uint32_t maxMs){
    drivePhase = 1;
    legStart = ES_Timer_GetTime();
    Motors_Set(DRIVE_SPEED, DRIVE_SPEED);
    Progress_ResetFar();                     // off the tape: far walls count too (right front is blind)
    ES_Timer_InitTimer(TOP_TIMER, maxMs);
    ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
}

// Drive out: does the tape under us count as the edge? Same as always (any front sensor on it),
// except when only the center sensor has been on it for ALONG_MS: we are driving along a line
// (a cross arm), so keep going. That line still counts if both side sensors then touch tape.
static uint8_t AtEdge(void){
    uint8_t bits = Tape_Get() & TAPE_FRONT_MASK;
    uint32_t now = ES_Timer_GetTime();
    if (!bits) {
        if (now - lastOnTapeMs > CONTACT_GAP_MS) { contactBits = 0; alongLine = 0; }   // that tape is behind us
        centerSince = 0;
        return FALSE;
    }
    lastOnTapeMs = now;
    if (bits == TAPE_FC) {
        if (!centerSince) centerSince = now;
        if (now - centerSince > ALONG_MS) alongLine = 1;
    } else centerSince = 0;
    if (CrossIgnore_Active()) { contactBits = 0; return FALSE; }   // still leaving the start cross
    contactBits |= bits;
    if ((contactBits & TAPE_FL) && (contactBits & TAPE_FR)) return TRUE;   // tape across our path
    return !alongLine;
}

static void StopDriving(void){
    Motors_Stop();
    ES_Timer_StopTimer(TOP_TIMER);
    ES_Timer_StopTimer(TICK_TIMER);
}

uint8_t InitRobotHSM(uint8_t Priority){
    MyPriority = Priority;
    Motors_Init();          // also starts PWM, which ShooterService uses
    Distance_Init();
    Sensors_Init();
    CurrentState = InitPState;
    return ES_PostToService(MyPriority, INIT_EVENT);
}

uint8_t PostRobotHSM(ES_Event ThisEvent){
    return ES_PostToService(MyPriority, ThisEvent);
}

ES_Event RunRobotHSM(ES_Event ThisEvent){
    uint8_t makeTransition = FALSE;
    RobotState_t nextState = CurrentState;
    ES_EventTyp_t t = ThisEvent.EventType;
    uint8_t tick = (t == ES_TIMEOUT && ThisEvent.EventParam == TICK_TIMER);
    uint8_t topT = (t == ES_TIMEOUT && ThisEvent.EventParam == TOP_TIMER);

    ES_Tattle();

    switch (CurrentState) {
    case InitPState:
        if (t == ES_INIT) {
            matchStart = ES_Timer_GetTime();
            nextState = WAIT_SENSORS; makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case WAIT_SENSORS:                       // ESP32 sends nothing until the gyro is calibrated
        if (t == ES_ENTRY) ES_Timer_InitTimer(TOP_TIMER, 100);
        else if (topT) {
            if (Distance_DataOK() || ES_Timer_GetTime() - matchStart > WAIT_MAX_MS) {
                if (!Distance_DataOK()) printf("No ESP32 data: timed turns, no lasers\r\n");
                startHeading = Heading();
                nextState = FirstState(); makeTransition = TRUE;
            } else ES_Timer_InitTimer(TOP_TIMER, 100);
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (t == TAPE_SENSOR_TRIPPED) {
            ThisEvent.EventType = ES_NO_EVENT;    // not moving yet
        }
        break;

    case DRIVE_OUT:                          // (turn first if asked), then drive straight to the edge tape
        if (t == ES_ENTRY) {
            ShooterOff();
            drivePhase = 0;
            contactBits = 0;
            alongLine = 0;
            centerSince = 0;
            if (driveTurnDeg) Turn_By(driveTurnDeg);
            else { CrossIgnore_Start(); StartDriving(DRIVE_MAX_MS); }
            driveTurnDeg = 0;                      // only once
        } else if (t == ES_EXIT) {
            StopDriving();
            CrossIgnore_Pause();
        } else if (t == TURN_DONE && drivePhase == 0) {
            CrossIgnore_Start();
            StartDriving(DRIVE_MAX_MS);
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (tick && drivePhase == 1) {      // look at the tape, not just tape changes
            if (AtEdge()) {                        // also when already on it after an evade
                edgeMode = EDGE_FROM_TAPE; nextState = RIDE_EDGE; makeTransition = TRUE;
            } else if (Progress_Stuck()) {
                printf("Drive out: stuck\r\n");
                evadeSaw = 0;
                returnState = DRIVE_OUT;
                nextState = LASER_EVADE; makeTransition = TRUE;
            } else ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (topT && drivePhase == 1) {      // no tape found: turn and try again
            printf("Drive out: no tape, turning\r\n");
            driveTurnDeg = GIVE_UP_TURN_DEG;
            nextState = DRIVE_OUT; makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (t == TAPE_SENSOR_TRIPPED) {
            if (drivePhase == 1 && AtEdge()) {
                edgeMode = EDGE_FROM_TAPE; nextState = RIDE_EDGE; makeTransition = TRUE;
            }
            ThisEvent.EventType = ES_NO_EVENT;       // turning, leaving the start cross, or a cross arm
        }
        break;

    case RIDE_EDGE:
        if (t == ES_ENTRY) {
            if (PRESPIN && TowersNeeded()) SpinUp(TOWER_CM);   // keep it ready for the banner
            else ShooterOff();
            InitEdgeSubHSM(edgeMode);
            break;
        }
        ThisEvent = RunEdgeSubHSM(ThisEvent);
        if (ThisEvent.EventType == AT_TOWER) {               // stopped at a banner
            nextState = TOWER_SHOT; makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (ThisEvent.EventType == AT_CORNER) {      // shot both on the way: done
            nextState = EndHuntNeeded() ? TO_CENTER : DONE; makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (ThisEvent.EventType == EDGE_FAILED) {     // lost the tape, could not get around a box, or a cross arm
            if (TEST_MODE) nextState = DONE;
            else if (ThisEvent.EventParam == EDGE_ENDED) {   // keep going straight to the edge
                driveTurnDeg = Edge_EndTurnDeg();             // (it spun left looking for a corner: face the arm's way again)
                nextState = DRIVE_OUT;
            }
            else if (TowersNeeded()) {                       // find the tape again
                if (SAFE_GIVE_UP && ThisEvent.EventParam == EDGE_LOST) driveTurnDeg = FieldTurnDeg();
                nextState = DRIVE_OUT;
            }
            else nextState = EndHuntNeeded() ? BOXES : DONE;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case TOWER_SHOT:                         // at the banner: stop rolling, back up a little, fire, ride on
        if (t == ES_ENTRY) {
            if (BANNER_BRAKE_MS) {                           // brake: a short reverse kills the forward roll
                tsPhase = 7;
                Motors_Set(-TOWER_BACKUP_SPEED, -TOWER_BACKUP_SPEED);
                ES_Timer_InitTimer(TOP_TIMER, BANNER_BRAKE_MS);
            } else {
                Motors_Stop();
                tsPhase = 0;
                ES_Timer_InitTimer(TOP_TIMER, TOWER_SETTLE_MS);
            }
            break;
        }
        if (t == ES_EXIT) { Motors_Stop(); ES_Timer_StopTimer(TOP_TIMER); ES_Timer_StopTimer(TICK_TIMER); break; }
        if (t == TAPE_SENSOR_TRIPPED) { ThisEvent.EventType = ES_NO_EVENT; break; }
        if (tsPhase == 7 && topT) {                          // braked: let it settle
            Motors_Stop();
            tsPhase = 0;
            ES_Timer_InitTimer(TOP_TIMER, TOWER_SETTLE_MS);
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (tsPhase == 0 && topT) {                   // stopped
            if (BANNER_CENTER && BANNER_ALIGN) {             // square up on the tape first
                tsPhase = 9;
                alignStart = ES_Timer_GetTime();
                ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
            } else if (BANNER_CENTER) {                      // straighten, back up over it (on it or rolled past it)
                TowerStraighten();
            } else if (TOWER_BACKUP_MS) {
                tsPhase = 1;
                Motors_Set(-TOWER_BACKUP_SPEED, -TOWER_BACKUP_SPEED);
                ES_Timer_InitTimer(TOP_TIMER, TOWER_BACKUP_MS);
            } else {
                TowerCheck();
            }
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (tsPhase == 1 && topT) {                   // backed up: check the wire, fire
            TowerCheck();
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (tsPhase == 6 && topT) {                   // shooter lined up: check the wire, fire
            TowerCheck();
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (tsPhase == 8 && topT) {                   // last check: a real tower has the track wire
            if (!USE_TRACKWIRE || Sensors_TrackWireSeen()) {
                tsPhase = 2;
                InitShootSubHSM(TOWER_BALLS, TOWER_CM);
            } else {
                printf("Tower: no track wire here, not a tower\r\n");
                edgeMode = EDGE_RESUME; nextState = RIDE_EDGE; makeTransition = TRUE;
            }
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (tsPhase == 9 && tick) {                   // square up: tape under the center sensor only
            uint8_t bits = Tape_Get() & TAPE_FRONT_MASK;
            uint8_t L = (bits & TAPE_FL) ? 1 : 0, R = (bits & TAPE_FR) ? 1 : 0;
            ThisEvent.EventType = ES_NO_EVENT;
            if (ES_Timer_GetTime() - alignStart > ALIGN_MAX_MS) {
                printf("Tower: could not square up\r\n");
                TowerStraighten();
            } else if (L && !R) {                            // tape on our left: right wheel forward
                Motors_Set(0, ALIGN_SPEED);
                ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
            } else if (R && !L) {                            // tape on our right: left wheel forward
                Motors_Set(ALIGN_SPEED, 0);
                ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
            } else {                                         // centered (or no tape to go by): straighten, back up
                if (bits == TAPE_FC) printf("Tower: square on the tape\r\n");
                TowerStraighten();
            }
        } else if (tsPhase == 10 && tick) {                  // straighten: one wheel until on the tape's heading
            int32_t err = alignTarget - Heading();
            ThisEvent.EventType = ES_NO_EVENT;
            if ((alignSign > 0 ? err <= GYRO_OK_X10 : err >= -GYRO_OK_X10) || !Distance_DataOK() ||
                ES_Timer_GetTime() - alignStart > ALIGN_MAX_MS) {
                Motors_Stop();
                tsPhase = 3;
                BannerBack();
            } else {
                if (alignSign > 0) Motors_Set(ALIGN_SPEED, 0);   // turn right: left wheel forward
                else Motors_Set(0, ALIGN_SPEED);                 // turn left: right wheel forward
                ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
            }
        } else if (tsPhase == 3 && tick) {                   // backing up over the banner
            uint8_t b = Sensors_Banner();
            if (b) { bOff = 0; if (bOn < 255) bOn++; }
            else { bOn = 0; if (bOff < 255) bOff++; }
            if (bOn >= BANNER_ON_TICKS) bSeen = 1;
            ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
            ThisEvent.EventType = ES_NO_EVENT;
            if (bSeen && bOff >= BANNER_ON_TICKS) {          // just went off: at its first edge, shoot here
                printf("Tower: at the banner edge\r\n");
                BannerShoot();
            } else if (ES_Timer_GetTime() - bPassMs > BANNER_MAX_MS) {
                if (bSeen) {                                 // still on it: shoot from here
                    printf("Tower: still on the banner backing up, shooting here\r\n");
                    BannerShoot();
                } else {                                     // never saw it again: fake banner
                    Motors_Stop();
                    ES_Timer_StopTimer(TICK_TIMER);
                    printf("Tower: banner not seen again, not a tower\r\n");
                    edgeMode = EDGE_RESUME; nextState = RIDE_EDGE; makeTransition = TRUE;
                }
            }
        } else if (tsPhase == 2) {
            ThisEvent = RunShootSubHSM(ThisEvent);
            if (ThisEvent.EventType == SHOT_DONE) {
                towersDone++;
                printf("Towers: %u/%u\r\n", towersDone, TOWERS_GOAL);
                ShooterOff();
                if (TowersNeeded() && !TEST_MODE) { edgeMode = EDGE_RESUME; nextState = RIDE_EDGE; }
                else nextState = AfterTowers();
                makeTransition = TRUE;
                ThisEvent.EventType = ES_NO_EVENT;
            }
        }
        break;

    case TO_CENTER:                          // corner: turn toward the cross, drive until its tape
        if (t == ES_ENTRY) {
            ShooterOff();
            drivePhase = 0;
            Turn_To(Edge_CornerFrom() + DEG(-90 + CENTER_TURN_DEG));
        } else if (t == ES_EXIT) {
            StopDriving();
        } else if (t == TURN_DONE && drivePhase == 0) {
            StartDriving(CENTER_MAX_MS);
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (topT && drivePhase == 1) {      // never saw the cross: scan here
            printf("To center: no cross, scanning here\r\n");
            movesFromCross = 255;
            nextState = BOXES; makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (tick && drivePhase == 1) {      // laser check is below
            ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (t == TAPE_SENSOR_TRIPPED) {
            if (drivePhase == 1 && (ThisEvent.EventParam & TAPE_FRONT_MASK) &&
                ES_Timer_GetTime() - legStart > CENTER_IGNORE_MS) {   // the cross
                printf("To center: at the cross\r\n");
                movesFromCross = 0;
                nextState = BOXES; makeTransition = TRUE;
            }
            ThisEvent.EventType = ES_NO_EVENT;     // turning, or still on the edge tape
        }
        break;

    case BOXES:                              // laser scan, shoot the closest thing on the field
        if (t == ES_ENTRY) {
            ShooterOff();
            if (startScanning) InitBoxSubHSM(1, 1);         // start: only the beacon, shoot from here
            else if (USE_OPP && HUNT_OPP) InitHuntSubHSM(movesFromCross <= 1);
            else InitBoxSubHSM(movesFromCross <= 1, 0);
            break;
        }
        if (USE_OPP && HUNT_OPP && !startScanning) ThisEvent = RunHuntSubHSM(ThisEvent);
        else ThisEvent = RunBoxSubHSM(ThisEvent);
        if (ThisEvent.EventType == TARGET_DONE) {
            uint8_t n = ThisEvent.EventParam;
            if (n) {
                Robot_ObstacleShot(n);
                if (!haveFirstShot) {
                    firstShot = (USE_OPP && HUNT_OPP && !startScanning) ? Hunt_ShotHeading() : Box_ShotHeading();
                    haveFirstShot = 1;
                }
            }
            if (startScanning) {                     // start scan done: face the start heading, drive out
                int32_t d = startHeading + DEG(START_TURN_DEG) - Heading();
                while (d > DEG(180)) d -= DEG(360);
                while (d <= -DEG(180)) d += DEG(360);
                startScanning = 0;
                driveTurnDeg = d / 10;
                printf("Start scan done, driving out\r\n");
                nextState = DRIVE_OUT;
            } else if (TEST_MODE || !EndHuntNeeded()) nextState = DONE;
            else {
                printf("%u balls left, moving and scanning again\r\n", Shooter_Ammo());
                nextState = RELOCATE;
            }
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case RELOCATE:                           // toward the beacon, or away from the first box, then scan again
        if (t == ES_ENTRY) {
            int32_t beacon;
            drivePhase = 0;
            relocBack = 0;
            if (USE_OPP && Box_BeaconHeading(&beacon)) Turn_To(beacon);   // last scan saw it, too far away
            else Turn_To(haveFirstShot ? firstShot + DEG(180) : Heading() + DEG(90));
        } else if (t == ES_EXIT) {
            StopDriving();
        } else if (t == TURN_DONE && drivePhase == 0) {
            StartDriving(RELOCATE_MS);
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (topT && drivePhase == 1) {      // far enough, or backed off the edge: scan here
            if (relocBack) movesFromCross = 255;   // at the edge now
            else if (movesFromCross < 255) movesFromCross++;
            nextState = BOXES; makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (tick && drivePhase == 1) {
            if ((Tape_Get() & TAPE_FRONT_MASK) && ES_Timer_GetTime() - legStart > RELOCATE_TAPE_MS) {
                relocBack = 1;                     // edge tape: back off it so the scan starts inside the field
                Motors_Set(-BACK_SPEED, -BACK_SPEED);
                ES_Timer_InitTimer(TOP_TIMER, RELOCATE_BACK_MS);
            }
            if (!relocBack) ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (t == TAPE_SENSOR_TRIPPED) {
            ThisEvent.EventType = ES_NO_EVENT;     // crossing the cross
        }
        break;

    case LASER_EVADE:                        // lasers are the bumpers: back up, shoot it, turn until clear
        if (t == ES_ENTRY) { ShooterOff(); InitLaserEvadeSubHSM(evadeSaw); break; }
        if (t == ES_EXIT) { Robot_ObstacleDone(); movesFromCross = 255; break; }
        ThisEvent = RunLaserEvadeSubHSM(ThisEvent);
        if (ThisEvent.EventType == EVADE_DONE) {
            nextState = AfterEvade(); makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

#if USE_BUMPERS
    case EVADE:                              // bumper evade (USE_BUMPERS)
        if (t == ES_ENTRY) { ShooterOff(); InitEvadeSubHSM(); break; }
        if (t == ES_EXIT) { Robot_ObstacleDone(); break; }
        ThisEvent = RunEvadeSubHSM(ThisEvent);
        if (ThisEvent.EventType == EVADE_DONE) {
            nextState = AfterEvade(); makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;
#endif

    case TEST_TURN:                          // turn, settle, print asked vs. got, turn back
        if (t == ES_ENTRY) {
            testStart = Heading();
            Turn_By(testSign * TEST_TURN_DEG);
        } else if (t == TURN_DONE) {
            ES_Timer_InitTimer(TOP_TIMER, 1500);        // let it coast to a stop, then measure
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (topT) {
            int32_t got = Heading() - testStart;
            printf("Turn: asked %d, got %ld.%ld deg\r\n", testSign * TEST_TURN_DEG,
                   (long)(got / 10), (long)((got < 0 ? -got : got) % 10));
            testSign = -testSign;
            testStart = Heading();
            Turn_By(testSign * TEST_TURN_DEG);
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (t == TAPE_SENSOR_TRIPPED) {
            ThisEvent.EventType = ES_NO_EVENT;          // turning in place
        }
        break;

    case TEST_ROAM:                          // test 14: drive straight, the lasers are the bumpers (laser check below)
        if (t == ES_ENTRY) {
            ShooterOff();
            drivePhase = 1;
            Motors_Set(DRIVE_SPEED, DRIVE_SPEED);
            Progress_ResetFar();
            ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
        } else if (t == ES_EXIT) {
            StopDriving();
        } else if (tick) {
            if (Progress_Stuck()) {
                printf("Roam: stuck\r\n");
                evadeSaw = 0;
                returnState = TEST_ROAM;
                nextState = LASER_EVADE; makeTransition = TRUE;
            } else ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (t == TAPE_SENSOR_TRIPPED) {
            ThisEvent.EventType = ES_NO_EVENT;     // no tape at home
        }
        break;

    case TEST_SPEEDS:                        // test 5: find the flywheel speed for each distance
        if (t == ES_ENTRY) {
            typed = 0;
            typing = 0;
            printf("Shooting speeds: number + Enter = speed, f = fire, + / - = speed 1 up / down, o = off, r = reset ball count\r\n");
            TestSpeed(TEST_SPEED);
            ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
        } else if (tick) {
            char c;
            while ((c = GetChar()) != 0) TestSpeedKey(c);
            ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (t == SHOOTER_READY) {
            wheelReady = 1;
            printf("Speed %u ready: f = fire\r\n", testSpeed);
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (t == BALL_FED) {
            printf("Fired at speed %u (%u balls left by count)\r\n", testSpeed, Shooter_Ammo());
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (t == FEED_FAILED) {
            printf("Feed failed: out of balls by count (r resets it) or jammed\r\n");
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (t == TAPE_SENSOR_TRIPPED) {
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case TEST_TABLE:                         // test 8: measure with the front laser, shoot with the ShotTable
        if (t == ES_ENTRY) {
            tablePhase = 0;
            printf("Table check: point the front laser at the target, f = shoot, r = reset ball count\r\n");
            ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
            break;
        }
        if (tick) {
            char c;
            while ((c = GetChar()) != 0) {
                if (c == 'r') { Shooter_Reload(); printf("Ball count reset to %u\r\n", Shooter_Ammo()); }
                else if (c == 'f' && tablePhase == 0) {
                    uint16_t mm = Laser_GetMM(LASER_C);
                    if (mm >= 1500) printf("No target in front of the laser\r\n");
                    else {
                        tableCm = (mm + LASER_AHEAD_MM) / 10;
                        tableHeading = Heading();
                        printf("Target at %u cm\r\n", tableCm);
                        tablePhase = 1;
                        Turn_To(tableHeading + DEG(SHOOTER_OFFSET_DEG));   // shooter faces it
                    }
                }
            }
            ES_Timer_InitTimer(TICK_TIMER, TICK_MS);
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (tablePhase == 1 && t == TURN_DONE) {
            tablePhase = 2;
            InitShootSubHSM(1, tableCm);
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (tablePhase == 2) {
            ThisEvent = RunShootSubHSM(ThisEvent);
            if (ThisEvent.EventType == SHOT_DONE) {
                printf("Fired %u at %u cm (%u balls left by count)\r\n", ThisEvent.EventParam, tableCm, Shooter_Ammo());
                ShooterOff();
                tablePhase = 3;
                Turn_To(tableHeading);                                     // face the target again
                ThisEvent.EventType = ES_NO_EVENT;
            }
        } else if (tablePhase == 3 && t == TURN_DONE) {
            tablePhase = 0;
            printf("Move the robot or the target, f = shoot again\r\n");
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (t == TAPE_SENSOR_TRIPPED) {
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case DONE:
        if (t == ES_ENTRY) {
            Motors_Stop();
            ShooterOff();
            printf("DONE in %lu s: towers %u, obstacles shot %u\r\n",
                   (unsigned long)((ES_Timer_GetTime() - matchStart) / 1000), towersDone, obstaclesShot);
        }
        ThisEvent.EventType = ES_NO_EVENT;        // ignore everything
        break;

    default:
        break;
    }

    // Global: driving off the tape and a laser is under 4 in -> LASER_EVADE
    if (!makeTransition && tick && OffTapeDriving() && Sensors_LaserNear()) {
        uint8_t p = Sensors_LaserNear();
        printf("Laser bump: L=%u C=%u R=%u\r\n", (p & NEAR_L) ? 1 : 0, (p & NEAR_C) ? 1 : 0, (p & NEAR_R) ? 1 : 0);
        evadeSaw = 1;
        returnState = CurrentState;
        nextState = LASER_EVADE; makeTransition = TRUE;
        ThisEvent.EventType = ES_NO_EVENT;
    }

#if USE_BUMPERS
    // Global: bump while driving off the tape -> bumper EVADE
    if (!makeTransition && t == BUMPER_PRESSED && ThisEvent.EventParam && OffTapeDriving()) {
        lastBump = ThisEvent.EventParam;
        returnState = CurrentState;
        nextState = EVADE; makeTransition = TRUE;
        ThisEvent.EventType = ES_NO_EVENT;
    }
#endif

    if (makeTransition == TRUE) {
        RunRobotHSM(EXIT_EVENT);
        Turn_Cancel();                        // never leave a turn running into the next state
        CurrentState = nextState;
        printf("[%lu s] HSM -> %s\r\n",
               (unsigned long)((ES_Timer_GetTime() - matchStart) / 1000), StateNames[CurrentState]);
        RunRobotHSM(ENTRY_EVENT);
    }

    ES_Tail();
    return ThisEvent;
}