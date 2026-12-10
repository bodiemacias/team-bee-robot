#ifndef ROBOTHSM_H
#define ROBOTHSM_H

#include "ES_Configure.h"
#include "ES_Framework.h"

// Tape bits (TAPE_SENSOR_TRIPPED param), 3 sensors in front
#define TAPE_FL     0x01
#define TAPE_FR     0x02
#define TAPE_FC     0x10    // front center
#define TAPE_FRONT_MASK (TAPE_FL | TAPE_FR | TAPE_FC)

// Bumper bits, one per corner (BUMPER_PRESSED param). Only used when USE_BUMPERS is 1
//          FL +--------+ FR
//             | robot  |
//          BL +--------+ BR
#define BUMP_FL     0x01
#define BUMP_FR     0x02
#define BUMP_BL     0x04
#define BUMP_BR     0x08
#define BUMP_FRONT_MASK (BUMP_FL | BUMP_FR)
#define BUMP_BACK_MASK  (BUMP_BL | BUMP_BR)
#define BUMP_LEFT_MASK  (BUMP_FL | BUMP_BL)
#define BUMP_RIGHT_MASK (BUMP_FR | BUMP_BR)

uint8_t InitRobotHSM(uint8_t Priority);
uint8_t PostRobotHSM(ES_Event ThisEvent);
ES_Event RunRobotHSM(ES_Event ThisEvent);

// Obstacles: every one we meet gets shot (it may be the opponent)
#define OBSTACLE_BALLS 2                     // balls fired at each obstacle
uint8_t Robot_ShootObstacle(void);           // 1 = shoot the obstacle we just met
void    Robot_ObstacleShot(uint8_t fired);   // count it (fired = balls fired at it)
void    Robot_ObstacleDone(void);            // got away from it (meeting one right after = the same one)

uint8_t RobotHSM_LastBump(void);             // last bump bits (old bumper evade)

#endif
