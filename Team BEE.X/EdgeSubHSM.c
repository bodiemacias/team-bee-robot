// EdgeSubHSM.c - follow the edge tape (tape and towers on our right), stop at each banner,
// go around a box on the tape.
//   new tape: ONTO_TAPE -> TURN_ALONG (left 90) -> FOLLOW
//   FOLLOW: banner -> AT_TOWER, corner stop -> AT_CORNER, big right turn -> TURN_AROUND
//   FOLLOW: box ahead (or stuck) -> go around it, see below (DETOUR_TIMED 1: timed moves, TT_MOVE)
//   FOLLOW (CROSS_END_CHECK 1): right after driving onto tape from the field (drive out, end of a detour),
//          the tape ends straight ahead = a cross arm -> EDGE_FAILED(EDGE_ENDED): drive out
//   EDGE_NO_TAPE (test at home): FOLLOW just drives straight, tape is ignored, the way back stops where it left
#include <stdio.h>
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "BOARD.h"
#include "Pins.h"
#include "RobotHSM.h"
#include "EdgeSubHSM.h"
#include "Tapeservice.h"
#include "EventCheckers.h"
#include "ShootSubHSM.h"
#include "ShooterService.h"
#include "Motion.h"
#include "Motors.h"
#include "Distance.h"
#include "BumperService.h"

// Following
#define EDGE_SPEED       75
#define SPIN_SPEED       90      // spin in place toward the tape
#define SEARCH_SPEED     90
#define END_SPIN_LEFT    1       // 1 = all sensors off the tape soon after the center was on it = the strip ended (a corner):
                                 //   after going straight NONE_STRAIGHT_TICKS, spin left until tape. 0 = search toward the last side seen
#define END_RECENT_MS    1000    // center on the tape this recently = the strip ended under us
#define END_TURN_DEG     20      // or already turned left this far from the strip = in the middle of a corner: keep turning left

#define CENTER_ARC  0   // 1 = center on with one side: curve toward that side while driving. 0 = spin in place
#define ARC_INNER   40   // inner wheel speed for that curve. Raise for a gentler curve
#define SIDE_PIVOT  0   // 1 = one side sensor alone: turn on the inner wheel (moves forward). 0 = spin in place
#define ARC_TIGHT_TICKS 20   // center + one side this many ticks in a row (20 ms each) = a corner: spin. 0 = off
#define NONE_STRAIGHT_TICKS 10   // no sensor on tape: keep going straight this many ticks (20 ms each) before searching. 0 = off

#define LOST_TAPE_MS     6000
#define SIDE_FROM_EVENTS 1       // 1 = every tape event also sets which side the tape was last on (a quick blip, like one
                                 //   sensor sweeping over the tape at the end of a turn, can fall between 20 ms ticks). 0 = ticks only
#define FOLLOW_STUCK_CHECK 0     // 1 = no laser reading changes for 1.5 s while driving along the tape: stuck, go around
#define CROSS_END_CHECK  1       // 1 = right after driving onto tape from the field: tape ends straight ahead = a cross arm, drive out
#define CROSS_WINDOW_MS  12000    // CROSS_END_CHECK: only this long after driving onto tape (raise it if the arms are long)
#define TAPE_END_MS      300     // CROSS_END_CHECK: center sensor was last on the tape, then none this long (driving straight)
#define END_LOOK         1       // 1 = then spin left looking for tape before calling it a cross arm: tape = a corner, keep following.
                                 //   None = cross arm: turn back and drive out. 0 = drive out right away
#define END_LOOK_MS      1200    // spin left this long (about 90 deg)
#define ONTO_TAPE_MS     500     // new tape: keep driving this long before the left turn (0 = off)
#define EDGE_MAX_MS      80000

// Banner (tape sensor on the shooter): stop there, RobotHSM shoots with no turn
#define TW_REARM_MS      3000    // no banner stop this long after starting to ride
#define BANNER_RIDE_SPEED 75     // riding speed while looking for banners (lower if it stops past the banner)
#define BANNER_TICKS     3       // banner seen this many ticks in a row (20 ms each)
#define TOWER_LASER_MM   200     // banner stop also needs the right laser (pointing right) under this: the tower. 0 = off
#define BANNER_WINDOW_MS 200     // BANNER_TICKS banner readings within this long count, gaps allowed (the sensor flickers).
                                 //   0 = in a row
#define TOWER_HOLD_MS    300     // right laser saw the tower this recently still counts (up close it only sees it now and then)
#define BANNER_NO_ESP    1       // 1 = ESP32 down: stop on the banner alone. 0 = no banner stops without the ESP32
                                 //   (the banner sensor shares its power: when the ESP32 drops, the banner reads "banner")
#define CORNER_DEG       60      // left turn this big = a corner
#define CORNER_STUCK_MS  4000    // following: center off the tape this long while L or R still see it = stuck at a corner:
                                 //   turn left to the next strip. 0 = off
#define CORNER_STUCK_TRIES 2     // that many corner turns without getting centered: give up

// Wrong way: going the right way every corner is a left turn
#define WRONG_WAY_CHECK  1       // 1 = a big right turn means we are riding the wrong way: turn around
#define WRONG_WAY_DEG    75      // right turn this big after aligning = wrong way (corners are 90)
#define ALIGN_TICKS      10      // centered this many ticks in a row (200 ms) before measuring turns

// Box on the tape: go around it into the field (left) in small steps, looking with the lasers
//   DT_BACK       back up from it
//   DT_FACE_OUT   turn left. The shooter now faces the box: shoot it first (DT_SHOOT)
//   DT_OUT        look, then one step out
//   DT_FACE_ALONG face along the tape and look: box still ahead -> another step out
//                 (first time it looks clear: one more short step for the robot's width)
//   DT_PASS       one step along, past it
//   DT_FACE_TAPE  face the tape and look: box still beside us -> another step along
//   DT_IN         drive back to the tape
//   DT_REJOIN     onto the tape (ONTO_TAPE_MS, only if it saw the tape), turn along it, follow
#define OBSTACLE_MM      150    // center laser closer than this while centered = box ahead
#define OBSTACLE_TICKS   2
#define AV_BACK_MS       1000     // box ahead: back up this long before turning
#define DT_SPEED         85
#define DETOUR_FROM_NOW  0       // 1 = go around using where the robot faces when it sees the box (ignore the strip heading)
#define SHOOT_ON_TAPE    1       // 1 = shoot a box on the tape if the beacon sees it. 0 = never (the hunt at the end shoots the opponent)

// Simple detour (DETOUR_TIMED 1): back up, left 90, out, right 90, along past the box, right 90, in to the tape, left 90, follow
#define DETOUR_TIMED     1 // 1 = this simple detour. 0 = step-and-look detour with laser looks (DT_ states below)
#define TT_GYRO_TURNS    1       // 0 = timed 90 deg turns (TT_TURN_MS). 1 = gyro turns (Turn_By, same as TEST_TURN)
#define TT_TURN_SPEED    85
#define TT_TURN_MS       1000     // a 90 deg turn, timed turns only. Short -> raise, too far -> lower
#define TT_OUT_MS        1700    // drive out into the field (far enough that our right side clears the box)
#define TT_ALONG_MS      4000    // drive along this long (past the box)
#define TT_SIDE_MM       0       // along: right laser closer than this = the box, ends the leg when it goes by. 0 = timer only
#define TT_IN_MAX_MS     0       // drive back in until the tape. 0 = no time limit
#define TT_TRIES         0       // go-arounds in one detour; one more = give up. 0 = no limit
#define CORNER_NO_BACK_MS 4000   // box seen this soon after a corner: don't back up (backing up crosses the strip we left). 0 = off

// Lasers only start a go-around, they never steer the detour:
//   something close ahead on the out, along or in leg -> back up, turn left, step TT_AROUND_MS, turn right, redo that leg
#define TT_GO_AROUND     1       // 0 = off
#define TT_AROUND_MS     2600    // the sideways step of a go-around
#define TT_AROUND_FLIP   1       // side step blocked (something close, or tape ahead): cut it short, next go-around goes the other way. 0 = off

// Tape on the along leg: the next strip (a corner) or a cross arm. Get on it, turn left, follow it:
//   crossbar (left and right both on tape) within TT_CROSS_RIDE_MS = it was a cross arm (ARM_BACK):
//     turn to face the edge (180), ride the arm back to its end, turn left, along again, in to the tape
//   no crossbar = real tape: the detour is over
#define TT_CROSS_RIDE_MS 5000    // about the time to follow 20 in (the arm is at most 18 in from where we cross it to the center)
#define TT_CROSS_IGNORE_MS 600   // start of that ride (and of the ride back down the arm): no checks yet, go straight
#define TT_CROSS_LOST_MS 1000     // after the along leg: no tape this long = not riding an arm, stop watching for a crossbar. 0 = off
#define TT_ALONG_TAPE_C  1       // along leg: tape counts only if the center or both sides see it (one side alone = tape beside us). 0 = any sensor
#define TT_CROSS_CLEAR_TICKS 20  // back from a cross arm: the along leg ignores tape until off tape this many ticks (20 ms each)
#define TT_HEADING_TURNS 1       // 1 = every detour turn goes to a gyro heading from the tape's heading (out = -90, along = 0,
                                 //     in = +90), so it always knows which way the edge is, however many go-arounds it does.
                                 //     0 = each turn is 90 from where it faces now
#define DT_NEAR_MM       300     // a laser closer than this = still in the way
#define STEP_MS          1600     // one step out into the field
#define SHORT_STEP_MS    800     // step out when only the right laser still sees the box
#define MARGIN_STEP_MS   800     // lane first looks clear: one more step out, room for the robot's right side (0 = off)
#define PASS_FIRST_MS    4000    // first step along: long enough to get past a normal box
#define PASS_STEP_MS     2000    // more steps along, if the box is still beside us
#define PASS_SIDE_MM     450     // right laser pointing right (LASER_R_AHEAD 0) closer than this = box beside us
#define PASS_MARGIN_MS   800     // box gone from the right laser: at least this much more (rest of the robot passes it)
#define PASS_EXTRA_MS    3000    // a step along runs up to this much longer while the box is still beside us
#define LOOK_MS          150     // stopped: wait this long for fresh laser readings
#define DT_LOOKS         2       // way out still blocked after this many looks: give up
#define SHOOT_SIDE_MM    600     // box shot: side laser must see something closer than this, or don't shoot. 0 = off
                                 //   (ESP down: no laser to check, shoots anyway)
#define DT_MAX_STEPS     8       // more steps than this: give up
#define OUT_TAPE_IGNORE_MS 600   // stepping out: ignore tape this long, and until off the tape we were on (it turns left on the tape)
#define DT_MAX_OUT_MS    4000    // never drive farther out than this from the tape
                                 // Tape while stepping out (the cross) also counts as this limit
#define DT_BACK_MS       400     // ran into the box on the way back in: back up this long
#define DT_IN_EXTRA_MS   2600     // way back in: no tape after the time we went out + this = stop
#define BOX_CM           40      // shot distance if the laser lost the box

#define TICK_MS 20

typedef enum { InitPSubState, ONTO_TAPE, TURN_ALONG, FOLLOW, TURN_AROUND,
               DT_BACK, DT_FACE_OUT, DT_SHOOT, DT_OUT, DT_FACE_ALONG, DT_PASS, DT_FACE_TAPE,
               DT_IN, DT_REJOIN, TT_MOVE, ARM_BACK, CORNER_TURN } EdgeState_t;
static const char *Names[] = { "Init", "ONTO_TAPE", "TURN_ALONG", "FOLLOW", "TURN_AROUND",
                               "DT_BACK", "DT_FACE_OUT", "DT_SHOOT", "DT_OUT", "DT_FACE_ALONG", "DT_PASS", "DT_FACE_TAPE",
                               "DT_IN", "DT_REJOIN", "TT_MOVE", "ARM_BACK", "CORNER_TURN" };

static EdgeState_t CurrentState = InitPSubState;
static uint8_t startMode;
static uint8_t noTape;                  // 1 = test without tape
static uint32_t startMs, lastTapeMs;
static int8_t lastSide;                 // side the tape was last on: +1 right, -1 left
static int32_t legHeading;              // heading along the current strip
static uint8_t aligned;                 // centered on the tape for ALIGN_TICKS since FOLLOW started
static int32_t tapeHeading;             // average heading while centered on this strip (straighten at a banner)
static uint8_t tapeKnown;
static int32_t stripHeading;            // heading of the last strip it was sure of (FOLLOW start, or centered on it)
static uint32_t lastCenterMs;           // FOLLOW: last time the center sensor was on the tape
static uint8_t stuckTurns;              // corner turns since it was last centered
static uint8_t fromCornerTurn;          // FOLLOW entry: 1 = back from CORNER_TURN, keep stripHeading
static uint8_t centerTicks;             // ticks in a row centered (010)
static uint8_t turnedAround;            // already turned around once this ride: don't check again
static uint8_t cornerStop = 0;          // >0 = corners left until stopping (towers done)
static int32_t cornerFrom;              // heading of the strip before that corner
static uint8_t obstTicks;
static uint8_t bannerTicks;             // banner seen this many ticks in a row
static uint8_t bannerArmed;             // banner went off since we started riding
static uint8_t prevBits;                // last tick's front tape bits
static uint8_t newTape;                 // 1 = just drove onto tape from the field (could be a cross arm)
static uint32_t newTapeMs;              // when
static uint32_t endSince;               // when the tape ended straight ahead (0 = it didn't)
static int32_t endHeading;              // heading when the tape ended (cross arm: drive out this way)

// going around a box
static int32_t avHeading;               // heading along the tape before the detour
static uint16_t boxMm;                  // center laser to the box after backing up
static uint16_t backMs;                 // DT_BACK: how long
static EdgeState_t afterBack;           // DT_BACK: where to go next
static uint8_t shootFirst;              // 1 = shoot the box on the first turn out
static uint8_t passed;                  // steps along so far
static uint16_t stepMs;                 // length of the next step out
static uint8_t marginDone;              // 1 = took the extra step for the robot's width
static uint32_t outMs;                  // time driven out from the tape (= how far from it)
static uint8_t steps;                   // steps out and along so far
static uint8_t looks;                   // DT_OUT: looks that found the way blocked
static uint8_t moving;                  // DT_OUT: 0 looking, 1 driving
static uint8_t offStrip;                // DT_OUT: front sensors have left the tape we were on
static uint8_t nearTicks;               // ticks in a row something was close ahead
static uint32_t moveStart;
static uint8_t sawTape;                 // DT_IN stopped because it saw the tape
static uint8_t sideSeen;                // DT_PASS: the right laser saw the box beside us
static uint32_t sideLast;               // DT_PASS: last time it saw it

// timed detour moves, in order (TT_MOVE runs one, then the next)
typedef struct { int8_t left, right; uint16_t ms; int16_t deg; } Move_t;   // deg: a turn (- = left), 0 = drive
static const Move_t ttMoves[] = {
    { -TT_TURN_SPEED, TT_TURN_SPEED, TT_TURN_MS, -90 },    // 0 turn left into the field (the shooter faces the box)
    { DT_SPEED, DT_SPEED, TT_OUT_MS, 0 },                  // 1 out
    { TT_TURN_SPEED, -TT_TURN_SPEED, TT_TURN_MS, 90 },     // 2 turn right, along the tape
    { DT_SPEED, DT_SPEED, TT_ALONG_MS, 0 },                // 3 along, past the box
    { TT_TURN_SPEED, -TT_TURN_SPEED, TT_TURN_MS, 90 },     // 4 turn right, to the tape
    { DT_SPEED, DT_SPEED, TT_IN_MAX_MS, 0 },               // 5 in, until the tape
    { EDGE_SPEED, EDGE_SPEED, ONTO_TAPE_MS, 0 },           // 6 onto the tape
    { -TT_TURN_SPEED, TT_TURN_SPEED, TT_TURN_MS, -90 },    // 7 turn left, along the tape. Then follow
    { -TT_TURN_SPEED, TT_TURN_SPEED, TT_TURN_MS, -90 },    // 8 go around: turn left
    { DT_SPEED, DT_SPEED, TT_AROUND_MS, 0 },               // 9 go around: step sideways
    { TT_TURN_SPEED, -TT_TURN_SPEED, TT_TURN_MS, 90 },     // 10 go around: turn right, then redo the leg we were on (ttResume)
};
#define TT_OUT        1
#define TT_ALONG      3
#define TT_IN         5
#define TT_LAST       7
#define TT_AROUND     8
#define TT_AROUND_END 10
static uint8_t ttStep;                  // TT_MOVE: which move
static uint8_t ttTries;                 // TT_MOVE: go-arounds so far in this detour
static uint8_t ttResume;                // TT_MOVE: the leg to redo after a go-around
static int8_t ttAroundDir;              // TT_MOVE: go-around side, -1 left, 1 right
static uint8_t closeTicks;              // TT_MOVE: ticks in a row something was close ahead
static uint8_t shotStarted;             // DT_SHOOT: 0 = still checking the side laser, 1 = shooting
static uint8_t bumpHeld;                // TT_MOVE: bumper was already pressed when the move started (ignored until let go)
static uint8_t inClear;                 // TT_MOVE in leg: front sensors were off tape at least once (left any tape we started on)
static uint8_t alongTapeOff;            // TT_MOVE: back from a cross arm, the along leg ignores tape until clear of it
static uint8_t clearTicks;              // TT_MOVE: ticks in a row with no tape under the front sensors
static uint8_t armRiding;               // ARM_BACK: 0 turning to face the edge, 1 riding the arm back, 2 turning along
static uint32_t armStart;               // ARM_BACK: when the ride started
static uint8_t armPrev;                 // ARM_BACK: last tick's front tape bits
static uint32_t armEndSince;            // ARM_BACK: when the arm ended straight ahead (0 = it didn't)
static uint8_t crossWatch;              // FOLLOW: got on tape from the along leg: crossbar soon = it was a cross arm
static uint32_t followMs;               // FOLLOW: when it started
static uint32_t lastCornerMs;           // last corner turned while following
static uint8_t cornerSeen;              // a corner was turned at least once

void Edge_SetCornerStop(uint8_t n){ cornerStop = n; }
int32_t Edge_CornerFrom(void){ return cornerFrom; }

static void StartTick(void){ ES_Timer_InitTimer(TICK_TIMER, TICK_MS); }

static uint8_t Near(uint8_t which){ return Laser_GetMM(which) < DT_NEAR_MM; }

// Banner stop: the right laser (pointing right) sees the tower right beside us.
// ESP32 link down (OK=0): no laser, so the banner sensor alone decides
static uint32_t towerSeenMs;             // last time the right laser saw the tower
static uint32_t bannerWinMs;             // when the current banner window started

static uint8_t TowerBeside(void){
    if (LASER_R_AHEAD || !TOWER_LASER_MM) return 1;
    if (!Distance_DataOK()) return BANNER_NO_ESP;
    return Laser_SideMM() < TOWER_LASER_MM || ES_Timer_GetTime() - towerSeenMs < TOWER_HOLD_MS;
}

static void ShooterOff(void){
    ES_Event e;
    e.EventType = SHOOTER_OFF;
    e.EventParam = 0;
    PostShooterService(e);
}

static uint8_t arcTicks;                // ticks in a row curving with the center on
static uint8_t noneTicks;               // ticks in a row with no sensor on tape
static uint8_t endLeft;                 // searching: 1 = the strip ended under us, spinning left for the next one

// One step of tape following at this forward speed
static void FollowStep(uint8_t L, uint8_t C, uint8_t R, int8_t speed){
    uint8_t arc = CENTER_ARC && C && ((L && !R) || (R && !L));
    if (arc) { if (arcTicks < 255) arcTicks++; }
    else arcTicks = 0;
    if (ARC_TIGHT_TICKS && arcTicks > ARC_TIGHT_TICKS) arc = 0;   // curving this long = a corner: spin
    if (L || C || R) { noneTicks = 0; endLeft = 0; }
    else if (noneTicks < 255) noneTicks++;
    if (noneTicks == NONE_STRAIGHT_TICKS + 1) {        // first search tick: did the strip end, or did we drift off a side?
        int32_t turned = Heading() - stripHeading;     // - = left of the strip we were on
        uint8_t ended = ES_Timer_GetTime() - lastCenterMs < END_RECENT_MS;
        uint8_t midCorner = Distance_DataOK() && turned < -DEG(END_TURN_DEG);
        endLeft = END_SPIN_LEFT && (ended || midCorner);
        if (endLeft) printf("Edge: lost the tape (%s, turned %ld), spinning left\r\n",
                            midCorner ? "mid-corner" : "strip ended", (long)(turned / 10));
        else printf("Edge: lost the tape (turned %ld), searching %s\r\n", (long)(turned / 10), lastSide > 0 ? "right" : "left");
    }
    if (L && !R) {
        lastSide = -1;
        if (arc) Motors_Set(ARC_INNER, speed);
        else if (SIDE_PIVOT && !C) Motors_Set(0, SPIN_SPEED);
        else Motors_Set(-SPIN_SPEED, SPIN_SPEED);
    } else if (R && !L) {
        lastSide = 1;
        if (arc) Motors_Set(speed, ARC_INNER);
        else if (SIDE_PIVOT && !C) Motors_Set(SPIN_SPEED, 0);
        else Motors_Set(SPIN_SPEED, -SPIN_SPEED);
    }
    else if (C || (L && R)) Motors_Set(speed, speed);
    else if (noneTicks <= NONE_STRAIGHT_TICKS) Motors_Set(speed, speed);   // center just slipped off: tape is still between L and R
    else if (endLeft) Motors_Set(-SPIN_SPEED, SPIN_SPEED);   // strip ended: corners are always left
    else if (lastSide > 0) Motors_Set(SEARCH_SPEED, 0);
    else Motors_Set(0, SEARCH_SPEED);
}

static void StartDetour(void){
    // strip heading: only trust it once centered on this strip. Not yet (just after a corner): use where we face now
    avHeading = (aligned && !DETOUR_FROM_NOW) ? legHeading : Heading();
    printf("Edge: going around, tape heading %ld, facing %ld (aligned %u)\r\n",
           (long)(avHeading / 10), (long)(Heading() / 10), aligned);
    backMs = AV_BACK_MS;
    if (CORNER_NO_BACK_MS && cornerSeen && ES_Timer_GetTime() - lastCornerMs < CORNER_NO_BACK_MS) {
        printf("Edge: box right after a corner, no back-up\r\n");
        backMs = 1;                               // (a 0 ms timer never fires)
    }
    afterBack = DETOUR_TIMED ? TT_MOVE : DT_FACE_OUT;
    ttStep = 0;
    ttTries = 0;
    ttAroundDir = -1;
    alongTapeOff = 0;
    crossWatch = 0;
    shootFirst = SHOOT_ON_TAPE && Robot_ShootObstacle();   // decide now: right after the last one = the same one
    passed = 0;
    stepMs = STEP_MS;
    marginDone = 0;
    outMs = 0;
    steps = 0;
}

static ES_Event CouldNotGetAround(void){
    ES_Event e;
    Motors_Stop();
    printf("Edge: could not get around\r\n");
    e.EventType = EDGE_FAILED;
    e.EventParam = EDGE_LOST;
    return e;
}

// Detour: heading of each leg, from the tape's heading. The edge is on our right (+90)
static int32_t TtHeading(uint8_t step){
    if (step == TT_OUT) return avHeading - DEG(90);   // into the field
    if (step == TT_IN) return avHeading + DEG(90);    // facing the edge
    return avHeading;                                 // along (and along the tape at the end)
}

// Detour: the heading a turn move ends at
static int32_t TtTurnTarget(uint8_t step){
    if (step == TT_AROUND) return TtHeading(ttResume) + ttAroundDir * DEG(90);   // go around: left (or right) of the leg we were on
    if (step == TT_AROUND_END) return TtHeading(ttResume);         // back to that leg
    return TtHeading(step + 1);                                    // the leg that comes next
}

// TT_MOVE: start the current move (ttStep)
static void TtStartMove(uint32_t now){
    uint16_t ms = ttMoves[ttStep].ms;
    if (ttStep == TT_IN && noTape) ms = TT_OUT_MS;         // test at home: back where it left
    sideSeen = 0;
    closeTicks = 0;
    clearTicks = 0;
    bumpHeld = (Bumpers_Get() & BUMP_FRONT_MASK) ? 1 : 0;
    moveStart = now;
    stepMs = ms;
    if (ttStep == TT_IN) inClear = !(Tape_Get() & TAPE_FRONT_MASK);
    uint8_t flip = (ttStep == TT_AROUND || ttStep == TT_AROUND_END) && ttAroundDir > 0;   // going around to the right: turns the other way
    if (TT_GYRO_TURNS && ttMoves[ttStep].deg) {                  // gyro turn, ends with TURN_DONE
        if (TT_HEADING_TURNS) Turn_To(TtTurnTarget(ttStep));
        else Turn_By(flip ? -ttMoves[ttStep].deg : ttMoves[ttStep].deg);
    }
    else {
        if (flip) Motors_Set(ttMoves[ttStep].right, ttMoves[ttStep].left);
        else Motors_Set(ttMoves[ttStep].left, ttMoves[ttStep].right);
        if (ttStep != TT_ALONG && !(ttStep == TT_IN && !ms))            // along, in: end in the tick below
            ES_Timer_InitTimer(SUB_TIMER, ms);
    }
    StartTick();
}

uint8_t InitEdgeSubHSM(uint8_t mode){
    startMode = mode;
    crossWatch = 0;
    noTape = (mode == EDGE_NO_TAPE);
    startMs = ES_Timer_GetTime();
    newTape = (mode == EDGE_FROM_TAPE);
    newTapeMs = startMs;
    bannerArmed = !Sensors_Banner();             // still at the last banner: wait for it to go off
    bannerTicks = 0;
    lastSide = 1;
    turnedAround = 0;
    stuckTurns = 0;
    fromCornerTurn = 0;
    stripHeading = Heading();
    if (mode != EDGE_RESUME) tapeKnown = 0;      // a new strip (RESUME: same strip, keep it)
    CurrentState = InitPSubState;
    return RunEdgeSubHSM(INIT_EVENT).EventType == ES_NO_EVENT;
}

int32_t Edge_StripHeading(void){ return stripHeading; }

// Cross arm end: degrees to turn back to the way it faced when the tape ended (it spun left looking for a corner)
int16_t Edge_EndTurnDeg(void){
    int32_t d = END_LOOK ? endHeading - Heading() : 0;
    while (d > DEG(180)) d -= DEG(360);
    while (d <= -DEG(180)) d += DEG(360);
    return (int16_t)(d / 10);
}

uint8_t Edge_TapeHeading(int32_t *heading){
    *heading = tapeHeading;
    return tapeKnown;
}

ES_Event RunEdgeSubHSM(ES_Event ThisEvent){
    uint8_t makeTransition = FALSE;
    EdgeState_t nextState = CurrentState;
    ES_EventTyp_t t = ThisEvent.EventType;
    uint8_t tick = (t == ES_TIMEOUT && ThisEvent.EventParam == TICK_TIMER);
    uint8_t subT = (t == ES_TIMEOUT && ThisEvent.EventParam == SUB_TIMER);
    uint32_t now = ES_Timer_GetTime();

    if (t == TAPE_SENSOR_TRIPPED) {
        uint8_t front = ThisEvent.EventParam & TAPE_FRONT_MASK;
        uint8_t across = TT_ALONG_TAPE_C ? ((front & TAPE_FC) || ((front & TAPE_FL) && (front & TAPE_FR))) : (front != 0);   // tape across our path
        ThisEvent.EventType = ES_NO_EVENT;
        if (noTape) {
            return ThisEvent;                             // test at home: no tape
        } else if (CurrentState == DT_IN && front) {      // back at the tape: stop right away
            Motors_Stop();
            sawTape = 1;
            printf("Edge: back at the tape\r\n");
            nextState = DT_REJOIN; makeTransition = TRUE;
        } else if (CurrentState == DT_PASS && front && outMs > DT_MAX_OUT_MS) {   // far out: that is the center cross
            ES_Timer_StopTimer(TICK_TIMER);
            return CouldNotGetAround();
        } else if (CurrentState == TT_MOVE && ttStep == TT_IN) {   // timed: back at the tape
            if (!front) { inClear = 1; return ThisEvent; }
            if (!inClear) return ThisEvent;               // still on tape it started the leg on (the crossbar)
            Motors_Stop();
            printf("Edge: back at the tape\r\n");
            ttStep++;
            nextState = TT_MOVE; makeTransition = TRUE;
        } else if (TT_AROUND_FLIP && CurrentState == TT_MOVE && ttStep == TT_AROUND + 1 && front) {   // side step: tape ahead, stop here
            Motors_Stop();
            printf("Edge: tape ahead on the side step, cutting it short\r\n");
            ttAroundDir = -ttAroundDir;               // next go-around: the other way
            ttStep = TT_AROUND_END;
            nextState = TT_MOVE; makeTransition = TRUE;
        } else if (CurrentState == TT_MOVE && ttStep == TT_ALONG && alongTapeOff) {
            return ThisEvent;                             // back from a cross arm: still on or near it
        } else if ((CurrentState == DT_PASS && front) || (CurrentState == TT_MOVE && ttStep == TT_ALONG && across)) {
            // tape ahead while passing = next strip (box near a corner) or a cross arm: get on it, turn left, follow
            Motors_Stop();
            ES_Timer_StopTimer(TICK_TIMER);
            printf("Edge: tape ahead while going around (corner or cross arm)\r\n");
            if (cornerStop && --cornerStop == 0) {
                cornerFrom = avHeading;
                ThisEvent.EventType = AT_CORNER;
                return ThisEvent;
            }
            crossWatch = (CurrentState == TT_MOVE);       // FOLLOW: crossbar soon = it was a cross arm
            lastCornerMs = now;
            cornerSeen = 1;
            lastSide = 1;                                 // the new strip will be on our right
            newTape = 1;
            newTapeMs = now;
            nextState = ONTO_TAPE_MS ? ONTO_TAPE : TURN_ALONG; makeTransition = TRUE;
        } else {
            if (SIDE_FROM_EVENTS && (front & TAPE_FL) && !(front & TAPE_FR)) lastSide = -1;   // search toward it if it's lost
            else if (SIDE_FROM_EVENTS && (front & TAPE_FR) && !(front & TAPE_FL)) lastSide = 1;
            return ThisEvent;                             // following reads the tape itself
        }
    }

    // front bump while following: same as a box ahead (the lasers missed it, or they are dead)
    if ((USE_BUMPERS || USE_FRONT_BUMPER) && t == BUMPER_PRESSED && (ThisEvent.EventParam & BUMP_FRONT_MASK) && CurrentState == FOLLOW) {
        printf("Edge: bump, going around\r\n");
        StartDetour();
        if (backMs < DT_BACK_MS) backMs = DT_BACK_MS;     // touching it: always back up before turning
        nextState = DT_BACK; makeTransition = TRUE;
        ThisEvent.EventType = ES_NO_EVENT;
    }

    if (!makeTransition) switch (CurrentState) {
    case InitPSubState:
        if (t == ES_INIT) {
            if (startMode == EDGE_RESUME || noTape) nextState = FOLLOW;
            else nextState = ONTO_TAPE_MS ? ONTO_TAPE : TURN_ALONG;   // new tape: get on it, then turn left
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case ONTO_TAPE:                                   // drive onto the tape before turning
        if (t == ES_ENTRY) {
            Motors_Set(EDGE_SPEED, EDGE_SPEED);
            ES_Timer_InitTimer(SUB_TIMER, ONTO_TAPE_MS);
        } else if (t == ES_EXIT) {
            Motors_Stop();
        } else if (subT) {
            nextState = TURN_ALONG; makeTransition = TRUE;
        }
        break;

    case TURN_ALONG:                                  // turn left so the tape and towers are on our right
        if (t == ES_ENTRY) Turn_By(-90);
        else if (t == TURN_DONE) { nextState = FOLLOW; makeTransition = TRUE; }
        break;

    case FOLLOW:
        if (t == ES_ENTRY) {
            lastTapeMs = now;
            legHeading = Heading();
            aligned = 0;
            centerTicks = 0;
            obstTicks = 0;
            prevBits = 0;
            endSince = 0;
            followMs = now;
            lastCenterMs = now;
            if (!fromCornerTurn) stripHeading = Heading();   // after a corner turn: keep the strip it was sure of
            fromCornerTurn = 0;
            Progress_Reset();
            StartTick();
        } else if (t == ES_EXIT) {
            crossWatch = 0;
            Motors_Stop();
            ES_Timer_StopTimer(TICK_TIMER);
        } else if (tick && noTape) {                  // test at home: drive straight, go around boxes
            if (Laser_FreshMM(LASER_C) < OBSTACLE_MM) obstTicks++;
            else obstTicks = 0;
            if (obstTicks >= OBSTACLE_TICKS || Progress_Stuck()) {
                printf("Edge: box ahead at %u mm (beacon %u)\r\n", Laser_FreshMM(LASER_C), Sensors_OppSeen());
                StartDetour();
                nextState = DT_BACK; makeTransition = TRUE;
                ThisEvent.EventType = ES_NO_EVENT;
                break;
            }
            Motors_Set(EDGE_SPEED, EDGE_SPEED);
            StartTick();
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (tick) {
            uint8_t bits = Tape_Get();
            uint8_t L = (bits & TAPE_FL) ? 1 : 0;
            uint8_t C = (bits & TAPE_FC) ? 1 : 0;
            uint8_t R = (bits & TAPE_FR) ? 1 : 0;
            if (L || C || R) lastTapeMs = now;
            if (C) lastCenterMs = now;

            // got on this tape from the along leg of a detour: a crossbar soon means it was a cross arm
            if (crossWatch && now - followMs > TT_CROSS_RIDE_MS) crossWatch = 0;     // none: real tape, detour over
            if (crossWatch && TT_CROSS_LOST_MS && now - lastTapeMs > TT_CROSS_LOST_MS) {   // not on tape: not riding an arm
                printf("Edge: no tape after the along leg, not watching for a crossbar\r\n");
                crossWatch = 0;
            }
            if (crossWatch && now - followMs > TT_CROSS_IGNORE_MS && L && R) {
                printf("Edge: crossbar, that was a cross arm: riding it back\r\n");
                crossWatch = 0;
                nextState = ARM_BACK; makeTransition = TRUE;
                ThisEvent.EventType = ES_NO_EVENT;
                break;
            }

            // centered for a while: measure turns from here (a quick swing across the tape doesn't count)
            if (C && !L && !R) { if (centerTicks < 255) centerTicks++; }
            else centerTicks = 0;
            if (!aligned && centerTicks >= ALIGN_TICKS) {
                aligned = 1;
                legHeading = Heading();
                stripHeading = legHeading;
                stuckTurns = 0;
            }
            if (aligned && C && !L && !R) {            // centered: average the strip's heading (only measures)
                tapeHeading = tapeKnown ? (tapeHeading * 7 + Heading()) / 8 : Heading();
                tapeKnown = 1;
            }
            int32_t turned = Heading() - legHeading;      // + = turned right

            // big right turn = grabbed the tape the wrong way: turn around
            if (WRONG_WAY_CHECK && aligned && !turnedAround && turned > DEG(WRONG_WAY_DEG)) {
                printf("Edge: wrong way, turning around\r\n");
                turnedAround = 1;                     // once per ride: no turning back and forth
                nextState = TURN_AROUND; makeTransition = TRUE;
                ThisEvent.EventType = ES_NO_EVENT;
                break;
            }

            // corner (a left turn)
            if (turned < -DEG(CORNER_DEG)) {
                lastCornerMs = now;                     // a box right after this: don't back up
                cornerSeen = 1;
                if (cornerStop && --cornerStop == 0) {  // towers done: stop at this corner
                    printf("Edge: corner\r\n");
                    cornerFrom = legHeading;
                    Motors_Stop();
                    ThisEvent.EventType = AT_CORNER;
                    break;
                }
                legHeading = Heading();
                aligned = 0; centerTicks = 0;           // set again once centered on the new strip
                tapeKnown = 0;
            }

            // banner: stop, RobotHSM shoots (not on the way to the corner stop)
            if (!cornerStop) {
                uint8_t b = Sensors_Banner();
                if (Distance_DataOK() && Laser_SideMM() < TOWER_LASER_MM) towerSeenMs = now;
                if (!b) bannerArmed = 1;
                if (b && bannerArmed) {
                    if (BANNER_WINDOW_MS && bannerTicks && now - bannerWinMs > BANNER_WINDOW_MS) bannerTicks = 0;   // window over: start again
                    if (!bannerTicks) bannerWinMs = now;
                    if (bannerTicks < 255) bannerTicks++;
                } else if (!BANNER_WINDOW_MS || now - bannerWinMs > BANNER_WINDOW_MS) bannerTicks = 0;
                if (bannerTicks == BANNER_TICKS && !TowerBeside()) {
                    if (!Distance_DataOK()) printf("Edge: banner but the ESP32 is down, not stopping\r\n");
                    else printf("Edge: banner but the right laser sees no tower (%u mm)\r\n", Laser_SideMM());
                }
                if (bannerTicks >= BANNER_TICKS && now - startMs > TW_REARM_MS && TowerBeside()) {
                    printf("Edge: banner\r\n");
                    Motors_Stop();
                    ThisEvent.EventType = AT_TOWER;
                    break;
                }
            }

            // box ahead, only counted when centered (a tower ahead at a corner doesn't count). Or stuck
            if (Laser_FreshMM(LASER_C) >= OBSTACLE_MM) obstTicks = 0;   // a frozen laser reads as nothing
            else if (C && !L && !R) obstTicks++;
            if (obstTicks >= OBSTACLE_TICKS || (FOLLOW_STUCK_CHECK && Progress_Stuck())) {
                if (obstTicks >= OBSTACLE_TICKS) printf("Edge: box ahead at %u mm (beacon %u)\r\n",
                                                        Laser_FreshMM(LASER_C), Sensors_OppSeen());
                else printf("Edge: stuck (L=%u C=%u R=%u mm), going around\r\n",
                            Laser_GetMM(LASER_L), Laser_GetMM(LASER_C), Laser_GetMM(LASER_R));
                StartDetour();
                nextState = DT_BACK; makeTransition = TRUE;
                ThisEvent.EventType = ES_NO_EVENT;
                break;
            }

            // stuck at a corner: L and R keep taking turns, the center never finds the tape
            if (CORNER_STUCK_MS && now - lastCenterMs > CORNER_STUCK_MS && now - lastTapeMs < 600) {   // L or R on in the last 600 ms
                lastCornerMs = now;
                cornerSeen = 1;
                if (cornerStop && --cornerStop == 0) {    // the corner it was supposed to stop at
                    printf("Edge: stuck at the corner stop\r\n");
                    cornerFrom = stripHeading;
                    Motors_Stop();
                    ThisEvent.EventType = AT_CORNER;
                    break;
                }
                if (++stuckTurns > CORNER_STUCK_TRIES) {
                    printf("Edge: stuck at a corner again, giving up\r\n");
                    Motors_Stop();
                    ThisEvent.EventType = EDGE_FAILED;
                    ThisEvent.EventParam = EDGE_LOST;
                    break;
                }
                printf("Edge: stuck at a corner, turning left to the next strip\r\n");
                nextState = CORNER_TURN; makeTransition = TRUE;
                ThisEvent.EventType = ES_NO_EVENT;
                break;
            }

            if (now - startMs > EDGE_MAX_MS || now - lastTapeMs > LOST_TAPE_MS) {
                printf("Edge: gave up\r\n");
                Motors_Stop();
                ThisEvent.EventType = EDGE_FAILED;
                ThisEvent.EventParam = EDGE_LOST;
                break;
            }

            // right after driving onto tape: tape ended straight ahead (center sensor was last) = a cross arm,
            // the edge never ends. Keep going straight; still no tape after TAPE_END_MS -> drive out from here
            if (CROSS_END_CHECK && newTape && now - newTapeMs < CROSS_WINDOW_MS &&
                !L && !C && !R && (prevBits == TAPE_FC || endSince)) {
                if (!endSince) { endSince = now; endHeading = Heading(); }
                if (now - endSince >= TAPE_END_MS + (END_LOOK ? END_LOOK_MS : 0)) {
                    printf("Edge: tape ended ahead (cross arm), driving out\r\n");
                    ThisEvent.EventType = EDGE_FAILED;
                    ThisEvent.EventParam = EDGE_ENDED;
                    break;
                }
                if (END_LOOK && now - endSince >= TAPE_END_MS) Motors_Set(-SPIN_SPEED, SPIN_SPEED);   // a corner? the next strip is to the left
                else Motors_Set(EDGE_SPEED, EDGE_SPEED);
                StartTick();
                ThisEvent.EventType = ES_NO_EVENT;
                break;
            }
            if (END_LOOK && endSince && now - endSince >= TAPE_END_MS) printf("Edge: tape to the left after the end: a corner, following\r\n");
            endSince = 0;
            prevBits = bits & TAPE_FRONT_MASK;

            FollowStep(L, C, R, cornerStop ? EDGE_SPEED : BANNER_RIDE_SPEED);
            if ((L && !R) || (R && !L)) Progress_Reset();   // spinning onto the tape: not driving forward
            StartTick();
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case ARM_BACK:                                    // at the crossbar: face the edge, ride the arm back to its end
        if (t == ES_ENTRY) {
            armRiding = 0;
            Turn_To(avHeading + DEG(90));             // facing the edge = back down the arm
        } else if (t == ES_EXIT) {
            Turn_Cancel();
            Motors_Stop();
            ES_Timer_StopTimer(TICK_TIMER);
        } else if (t == TURN_DONE && armRiding == 2) {   // facing along the edge again: finish the along leg
            alongTapeOff = 1;                         // ignore tape until clear of the arm
            ttStep = TT_ALONG;
            nextState = TT_MOVE; makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (t == TURN_DONE && !armRiding) {
            armRiding = 1;
            armStart = now;
            armPrev = 0;
            armEndSince = 0;
            StartTick();
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (tick && armRiding == 1) {
            uint8_t bits = Tape_Get() & TAPE_FRONT_MASK;
            uint8_t L = (bits & TAPE_FL) ? 1 : 0;
            uint8_t C = (bits & TAPE_FC) ? 1 : 0;
            uint8_t R = (bits & TAPE_FR) ? 1 : 0;
            uint8_t end = 0;
            if (now - armStart < TT_CROSS_IGNORE_MS) Motors_Set(EDGE_SPEED, EDGE_SPEED);   // off the crossbar first
            else if (bits) { armEndSince = 0; FollowStep(L, C, R, EDGE_SPEED); }
            else if ((armPrev & TAPE_FC) || armEndSince) {  // tape ended with the center on it: the arm's end
                if (!armEndSince) armEndSince = now;
                Motors_Set(EDGE_SPEED, EDGE_SPEED);
                if (now - armEndSince >= TAPE_END_MS) end = 1;
            } else if (!armPrev) Motors_Set(EDGE_SPEED, EDGE_SPEED);   // never on the arm: straight down until the time limit
            else FollowStep(L, C, R, EDGE_SPEED);     // drifted off one side: steer back
            if (now - armStart >= TT_CROSS_RIDE_MS) end = 1;     // never found the end: stop here anyway
            if (bits) armPrev = bits;
            if (end) {
                Motors_Stop();
                printf("Edge: end of the cross arm, going around again\r\n");
                armRiding = 2;
                Turn_To(avHeading);                   // turn left to face along the edge
            } else StartTick();
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case TURN_AROUND:                                 // wrong way: 180 in place, then follow
        if (t == ES_ENTRY) { Turn_By(180); tapeKnown = 0; }
        else if (t == TURN_DONE) { nextState = FOLLOW; makeTransition = TRUE; }
        break;

    case CORNER_TURN:                                 // stuck at a corner: face the next strip (left of this one), then follow
        if (t == ES_ENTRY) {
            Turn_To(stripHeading - DEG(90));
            tapeKnown = 0;
        } else if (t == ES_EXIT) {
            Turn_Cancel();
        } else if (t == TURN_DONE) {
            fromCornerTurn = 1;
            nextState = FOLLOW; makeTransition = TRUE;
        }
        break;

    case DT_BACK:                                     // back up (from the box, or off it on the way in)
        if (t == ES_ENTRY) {
            Motors_Set(-BACK_SPEED, -BACK_SPEED);
            ES_Timer_InitTimer(SUB_TIMER, backMs);
        } else if (t == ES_EXIT) {
            Motors_Stop();
        } else if (subT) {
            if (shootFirst) boxMm = Laser_GetMM(LASER_C);   // shot distance
            nextState = afterBack; makeTransition = TRUE;
        }
        break;

    case DT_FACE_OUT:                                 // face into the field (the shooter now faces the box)
        if (t == ES_ENTRY) Turn_To(avHeading - DEG(90));
        else if (t == TURN_DONE) {
            nextState = shootFirst ? DT_SHOOT : DT_OUT;
            shootFirst = 0;
            makeTransition = TRUE;
        }
        break;

    case DT_SHOOT:                                    // it may be the opponent
        if (t == ES_ENTRY) {
            shotStarted = 0;
            ES_Timer_InitTimer(SUB_TIMER, SHOOT_SIDE_MM ? LOOK_MS : 1);   // fresh side laser reading after the turn
            break;
        }
        if (t == ES_EXIT) ES_Timer_StopTimer(SUB_TIMER);
        if (!shotStarted) {                           // side laser on the box before committing to the shot
            if (subT) {
                uint16_t side = Laser_SideMM();
                if (SHOOT_SIDE_MM && Distance_DataOK() && side >= SHOOT_SIDE_MM) {
                    printf("Edge: side laser sees nothing (%u mm), not shooting\r\n", side);
                    nextState = DETOUR_TIMED ? TT_MOVE : DT_OUT; makeTransition = TRUE;
                } else {
                    if (SHOOT_SIDE_MM) printf("Edge: side laser sees it at %u mm, shooting\r\n", side);
                    shotStarted = 1;
                    InitShootSubHSM(OBSTACLE_BALLS, (boxMm < 1500) ? (boxMm + LASER_AHEAD_MM) / 10 : BOX_CM);
                }
                ThisEvent.EventType = ES_NO_EVENT;
            }
            break;
        }
        ThisEvent = RunShootSubHSM(ThisEvent);
        if (ThisEvent.EventType == SHOT_DONE) {
            Robot_ObstacleShot(ThisEvent.EventParam);
            ShooterOff();
            nextState = DETOUR_TIMED ? TT_MOVE : DT_OUT; makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case DT_OUT:                                      // look, then one step into the field
        if (t == ES_ENTRY) {
            moving = 0;
            looks = 0;
            ES_Timer_InitTimer(SUB_TIMER, LOOK_MS);   // fresh readings after the turn
        } else if (t == ES_EXIT) {
            Motors_Stop();
            ES_Timer_StopTimer(TICK_TIMER);
        } else if (subT && !moving) {
            if (Near(LASER_L) || Near(LASER_C) || Near(LASER_R)) {   // something in the way out
                if (++looks >= DT_LOOKS) { ThisEvent = CouldNotGetAround(); break; }
                ES_Timer_InitTimer(SUB_TIMER, LOOK_MS);              // look again
            } else {
                moving = 1;
                nearTicks = 0;
                offStrip = !(Tape_Get() & TAPE_FRONT_MASK);
                moveStart = now;
                Motors_Set(DT_SPEED, DT_SPEED);
                StartTick();
            }
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (tick && moving) {
            uint32_t ran = now - moveStart;
            uint8_t onTape = !noTape && (Tape_Get() & TAPE_FRONT_MASK);
            if (!onTape) offStrip = 1;                // off the tape we started on
            if (onTape && offStrip && outMs + ran >= OUT_TAPE_IGNORE_MS) {   // new tape out in the field = the cross: as far out as we go
                Motors_Stop();
                printf("Edge: tape while stepping out (the cross), no farther out\r\n");
                outMs = DT_MAX_OUT_MS + 1;
                steps++;
                nextState = DT_FACE_ALONG; makeTransition = TRUE;
                ThisEvent.EventType = ES_NO_EVENT;
                break;
            }
            if (Near(LASER_L) || Near(LASER_C) || Near(LASER_R)) nearTicks++;
            else nearTicks = 0;
            if (ran >= stepMs || nearTicks >= 2) {    // step done, or something close: stop early
                Motors_Stop();
                if (nearTicks >= 2) printf("Edge: something ahead, step cut short\r\n");
                outMs += ran;
                steps++;
                nextState = DT_FACE_ALONG; makeTransition = TRUE;
            } else StartTick();
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case DT_FACE_ALONG:                               // face along the tape and look for the box
        if (t == ES_ENTRY) {
            Turn_To(avHeading);
        } else if (t == TURN_DONE) {
            ES_Timer_InitTimer(SUB_TIMER, LOOK_MS);
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (subT) {
            if (steps >= DT_MAX_STEPS) { ThisEvent = CouldNotGetAround(); break; }
            if ((Near(LASER_L) || Near(LASER_C) || Near(LASER_R)) && outMs >= DT_MAX_OUT_MS) {
                ThisEvent = CouldNotGetAround();      // would have to go too far out
                break;
            }
            if (Near(LASER_L) || Near(LASER_C)) { stepMs = STEP_MS; nextState = DT_FACE_OUT; }        // still ahead
            else if (Near(LASER_R)) { stepMs = SHORT_STEP_MS; nextState = DT_FACE_OUT; }              // only its corner
            else if (!marginDone && MARGIN_STEP_MS) { marginDone = 1; stepMs = MARGIN_STEP_MS; nextState = DT_FACE_OUT; } // room for our width
            else nextState = DT_PASS;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case DT_PASS:                                     // one step along, past the box
        if (t == ES_ENTRY) {
            nearTicks = 0;
            sideSeen = 0;
            moveStart = now;
            Motors_Set(DT_SPEED, DT_SPEED);
            StartTick();
        } else if (t == ES_EXIT) {
            Motors_Stop();
            ES_Timer_StopTimer(TICK_TIMER);
        } else if (tick) {
            uint32_t ran = now - moveStart;
            uint32_t limit = passed ? PASS_STEP_MS : PASS_FIRST_MS;
            uint8_t beside = Laser_SideMM() < PASS_SIDE_MM;   // right laser pointing right sees the box
            if (beside) { sideSeen = 1; sideLast = now; }
            // box in our way (right laser: only when about to touch, it also sees past the tape)
            if (Near(LASER_L) || Near(LASER_C) || (Sensors_LaserNear() & NEAR_R)) nearTicks++;
            else nearTicks = 0;
            if (nearTicks >= 2) {                     // not out far enough: step out more
                Motors_Stop();
                printf("Edge: box still in the way\r\n");
                steps++;
                stepMs = STEP_MS;
                nextState = DT_FACE_OUT; makeTransition = TRUE;
            } else if ((ran >= limit && !beside && (!sideSeen || now - sideLast >= PASS_MARGIN_MS)) ||
                       ran >= limit + PASS_EXTRA_MS) {        // long enough, and the right laser saw it go by
                Motors_Stop();
                if (ran > limit) printf("Edge: passed more, the box was still beside us\r\n");
                steps++;
                passed++;
                nextState = DT_FACE_TAPE; makeTransition = TRUE;
            } else StartTick();
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case DT_FACE_TAPE:                                // face the tape and look: is the box still beside us?
        if (t == ES_ENTRY) {
            Turn_To(avHeading + DEG(90));
        } else if (t == TURN_DONE) {
            ES_Timer_InitTimer(SUB_TIMER, LOOK_MS);
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (subT) {
            if (Near(LASER_L) || Near(LASER_C) || Near(LASER_R)) {   // still beside us: pass more
                if (steps >= DT_MAX_STEPS) { ThisEvent = CouldNotGetAround(); break; }
                nextState = DT_FACE_ALONG;
            } else nextState = DT_IN;
            makeTransition = TRUE;
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case DT_IN:                                       // drive back to the tape (tape event above stops it)
        if (t == ES_ENTRY) {
            sawTape = 0;
            moveStart = now;
            Motors_Set(DT_SPEED, DT_SPEED);
            Progress_Reset();
            StartTick();
        } else if (t == ES_EXIT) {
            Motors_Stop();
            ES_Timer_StopTimer(TICK_TIMER);
        } else if (tick) {
            uint32_t ran = now - moveStart;
            if (noTape && ran >= outMs) {                         // test at home: back where it left
                Motors_Stop();
                nextState = DT_REJOIN; makeTransition = TRUE;
            } else if (!noTape && (Tape_Get() & TAPE_FRONT_MASK)) {   // backup check, every 20 ms
                Motors_Stop();
                sawTape = 1;
                printf("Edge: back at the tape\r\n");
                nextState = DT_REJOIN; makeTransition = TRUE;
            } else if ((Sensors_LaserNear() & (NEAR_L | NEAR_C)) || Progress_Stuck()) {   // hit the box: still there
                Motors_Stop();
                printf("Edge: box still there, backing up\r\n");
                outMs = (outMs > ran) ? outMs - ran : 0;          // now this far from the tape
                outMs += DT_BACK_MS;
                backMs = DT_BACK_MS;
                afterBack = DT_FACE_ALONG;
                nextState = DT_BACK; makeTransition = TRUE;
            } else if (ran > outMs + DT_IN_EXTRA_MS) {            // never saw it: stop before the edge
                Motors_Stop();
                printf("Edge: no tape on the way back, stopping\r\n");
                nextState = DT_REJOIN; makeTransition = TRUE;
            } else StartTick();
            ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    case DT_REJOIN:                                   // onto the tape (only if we saw it), turn back along it, follow
        if (t == ES_ENTRY) {
            moving = 1;
            if (sawTape) Motors_Set(EDGE_SPEED, EDGE_SPEED);
            ES_Timer_InitTimer(SUB_TIMER, (sawTape && ONTO_TAPE_MS) ? ONTO_TAPE_MS : 1);
        } else if (t == ES_EXIT) {
            Motors_Stop();
        } else if (subT && moving) {
            moving = 0;
            Motors_Stop();
            Turn_To(avHeading);
            ThisEvent.EventType = ES_NO_EVENT;
        } else if (t == TURN_DONE) {
            lastSide = 1;                             // tape is on the right: search that way
            newTape = 1;                              // that was tape from the field side: could be a cross arm
            newTapeMs = now;
            Robot_ObstacleDone();
            printf("Edge: around the box\r\n");
            nextState = FOLLOW; makeTransition = TRUE;
        }
        break;

    case TT_MOVE:                                     // simple detour: one move from ttMoves, then the next
        if (t == ES_ENTRY) {
            TtStartMove(now);
        } else if (t == ES_EXIT) {
            Turn_Cancel();
            Motors_Stop();
            ES_Timer_StopTimer(SUB_TIMER);
            ES_Timer_StopTimer(TICK_TIMER);
        } else {
            uint8_t gyroTurn = TT_GYRO_TURNS && ttMoves[ttStep].deg;
            uint8_t done = gyroTurn ? (t == TURN_DONE) : subT;
            if (tick) {
                uint8_t leg = (ttStep == TT_OUT || ttStep == TT_ALONG || ttStep == TT_IN);   // a drive that can go around things
                uint16_t c = Laser_FreshMM(LASER_C), l = Laser_FreshMM(LASER_L);
                uint8_t pressed = (Bumpers_Get() & BUMP_FRONT_MASK) ? 1 : 0;
                if (!pressed) bumpHeld = 0;
                uint8_t bump = USE_FRONT_BUMPER && pressed && !bumpHeld;   // only a new press counts
                if (c < OBSTACLE_MM || l < OBSTACLE_MM) { if (closeTicks < 255) closeTicks++; }
                else closeTicks = 0;
                uint8_t blocked = (closeTicks >= OBSTACLE_TICKS) || bump;   // laser close, or ran into it
                if (ttStep == TT_ALONG) {                 // past the box: time is up (or the right laser saw it go by)
                    uint32_t ran = now - moveStart;
                    uint8_t beside = TT_SIDE_MM && Laser_SideMM() < TT_SIDE_MM;
                    if (beside) { sideSeen = 1; sideLast = now; }
                    if (sideSeen && !beside && now - sideLast >= PASS_MARGIN_MS) {
                        printf("Edge: right laser saw the box go by\r\n");
                        done = 1;
                    } else if ((ran >= stepMs && !beside && !sideSeen) || ran >= stepMs + PASS_EXTRA_MS) done = 1;
                }
                if (ttStep == TT_ALONG && alongTapeOff) {     // back from a cross arm: watch for tape again once clear of it
                    if (Tape_Get() & TAPE_FRONT_MASK) clearTicks = 0;
                    else if (++clearTicks >= TT_CROSS_CLEAR_TICKS) alongTapeOff = 0;
                }
                if (ttStep == TT_IN && !noTape && !(Tape_Get() & TAPE_FRONT_MASK)) inClear = 1;
                if (ttStep == TT_IN && !noTape && inClear && (Tape_Get() & TAPE_FRONT_MASK)) {   // backup check
                    Motors_Stop();
                    printf("Edge: back at the tape\r\n");
                    ttStep++;
                    nextState = TT_MOVE; makeTransition = TRUE;
                } else if (TT_GO_AROUND && leg && blocked) {   // something close ahead: go around it
                    Motors_Stop();
                    if (TT_TRIES && ++ttTries > TT_TRIES) { ThisEvent = CouldNotGetAround(); break; }
                    printf("Edge: something close ahead (C=%u L=%u mm, bump %u), going around it on the %s\r\n", c, l, bump, ttAroundDir < 0 ? "left" : "right");
                    ttResume = ttStep;                    // then redo this leg
                    backMs = DT_BACK_MS;
                    afterBack = TT_MOVE;
                    ttStep = TT_AROUND;
                    nextState = DT_BACK; makeTransition = TRUE;
                } else if (TT_AROUND_FLIP && ttStep == TT_AROUND + 1 && blocked) {   // side step: something close, stop here
                    Motors_Stop();
                    ES_Timer_StopTimer(SUB_TIMER);
                    printf("Edge: something close on the side step (C=%u L=%u mm, bump %u), cutting it short\r\n", c, l, bump);
                    ttAroundDir = -ttAroundDir;           // next go-around: the other way
                    done = 1;
                } else if (!done) StartTick();
            }
            if (done && !makeTransition) {            // move done
                Motors_Stop();
                if (ttStep == TT_IN && !noTape) {     // never saw the tape: don't drive farther, just turn along
                    printf("Edge: no tape on the way back\r\n");
                    ttStep = TT_LAST;
                    nextState = TT_MOVE;
                } else if (ttStep == 0 && shootFirst) {   // facing out: the shooter faces the box
                    shootFirst = 0;
                    ttStep = TT_OUT;
                    nextState = DT_SHOOT;
                } else if (ttStep == TT_LAST) {       // along the tape again
                    lastSide = 1;
                    newTape = 1;
                    newTapeMs = now;
                    alongTapeOff = 0;
                    Robot_ObstacleDone();
                    printf("Edge: around the box\r\n");
                    nextState = FOLLOW;
                } else {
                    if (ttStep == TT_OUT || ttStep == TT_ALONG) ttAroundDir = -1;   // leg done: go around to the left again
                    ttStep = (ttStep == TT_AROUND_END) ? ttResume : ttStep + 1;
                    nextState = TT_MOVE;
                }
                makeTransition = TRUE;
            }
            if (t == ES_TIMEOUT || t == TURN_DONE) ThisEvent.EventType = ES_NO_EVENT;
        }
        break;

    default:
        break;
    }

    if (makeTransition) {
        if (ThisEvent.EventType == TURN_DONE || ThisEvent.EventType == ES_TIMEOUT)
            ThisEvent.EventType = ES_NO_EVENT;
        RunEdgeSubHSM(EXIT_EVENT);
        CurrentState = nextState;
        printf("Edge -> %s\r\n", Names[CurrentState]);
        RunEdgeSubHSM(ENTRY_EVENT);
    }
    return ThisEvent;
}