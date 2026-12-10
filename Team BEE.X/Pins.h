// Pins.h - every pin on the robot, in one place.
// Change a wire -> change it here. Nothing else needs to change.
//
// RESERVED - do not use:
//   X6  = UART2 RX from the ESP32 (lasers + gyro)
//   X3 is also UART2 TX on the chip, but TX is never turned on, so X3 is a normal pin.
//   Z12 = UART1 RX (USB serial / printf)
// PWM-capable pins: X11, Y4, Y10, Y12, Z6
#ifndef PINS_H
#define PINS_H

#include "IO_Ports.h"
#include "pwm.h"

// Drive motors (L298). The left motor is on the ENB / IN3-IN4 side
#define LEFT_EN_PWM     PWM_PORTY12     // ENB
#define RIGHT_EN_PWM    PWM_PORTY10     // ENA
// Direction pins: each one can be on any port
#define LEFT_IN1_PORT   PORTZ
#define LEFT_IN1_PIN    PIN3
#define LEFT_IN2_PORT   PORTZ
#define LEFT_IN2_PIN    PIN4
#define RIGHT_IN3_PORT  PORTY
#define RIGHT_IN3_PIN   PIN5
#define RIGHT_IN4_PORT  PORTY
#define RIGHT_IN4_PIN   PIN7
#define LEFT_FLIP       0               // 1 if this wheel runs backwards
#define RIGHT_FLIP      0

// Shooter
#define SHOOTER_PWM     PWM_PORTX11     // shooter flywheel motor driver
#define SHOOTER_OFFSET_DEG -90          // turn this much from a target so the shooter faces it (-90: shooter on the right)
#define BEACON_ANGLE_DEG   0            // where the beacon detector points, from the front (+ = right). Facing forward: 0
#define LOADER_PWM      PWM_PORTZ06     // loader wheel motor driver
#define BALL_PORT       PORTZ           // ball sensor (tape sensor at the loader)
#define BALL_PIN        PIN10
#define BALL_ACTIVE_HIGH 1              // 1 = HIGH when a ball is in front of it

// Bumpers (off: USE_BUMPERS 0). One per corner, same order as the BUMP_xx bits: FL, FR, BL, BR
#define NUM_BUMPERS     4
#define BUMPER_PORTS    { PORTY, PORTZ, PORTZ, PORTZ }
#define BUMPER_PINS     { PIN3, PIN5,  PIN8,  PIN9  }
//                         FL=Y11 FR=Z3  RF=Z4  RB=Y8  BL=Y3  BR=Y7  LB=Y4  LF=Y6
#define BUMP_ACTIVE_LOW 0               // 0 = pin reads HIGH when pressed

// Front bumper: one switch, front center. Works with USE_BUMPERS 0 (the corner bumpers stay off)
#define USE_FRONT_BUMPER 1              // 1 = bump = something ahead: on the tape go around it, in the hunt shoot it. 0 = off
#define FRONT_BUMP_PORT PORTZ
#define FRONT_BUMP_PIN  PIN7            // reads like BUMP_ACTIVE_LOW above

// Tape sensors (3 in front)
#define TAPE_FL_PORT    PORTX           // front left
#define TAPE_FL_PIN     PIN5
#define TAPE_FC_PORT    PORTX           // front center
#define TAPE_FC_PIN     PIN3
#define TAPE_FR_PORT    PORTX           // front right
#define TAPE_FR_PIN     PIN8
#define TAPE_ACTIVE_LOW 0               // 1 = pin reads LOW on black tape
#define TAPE_FC_ANALOG  1               // 1 = center sensor is analog-only: read it on TAPE_FC_AD (3.3 V max). 0 = digital pin above
#define TAPE_FC_AD      AD_PORTV5       // (V5 is also the track wire's pin: keep USE_TRACKWIRE 0)
#define TAPE_FC_ON      300             // A/D (0-1023 = 0-3.3 V) at or past this = on tape. Set from the printed values
#define TAPE_FC_OFF     220             // at or past this the other way = off tape. In between keeps the last answer
                                        //   reading goes UP on tape: ON above OFF. Goes DOWN on tape: ON below OFF

// Banner sensor (tape sensor on the shooter, looking at the tower)
#define BANNER_PORT     PORTY
#define BANNER_PIN      PIN9
#define BANNER_ACTIVE_HIGH 1            // 1 = HIGH when it sees the banner
#define BANNER_ANALOG   1               // 1 = banner sensor is analog-only: read it on BANNER_AD (3.3 V max). 0 = digital pin above
#define BANNER_AD       AD_PORTV7       // (V3 is also OPP_AD_PIN: keep OPP_DIGITAL 1)
#define BANNER_ON       300             // A/D at or past this = banner. Set from the printed values
#define BANNER_OFF      700             // at or past this the other way = no banner. In between keeps the last answer
                                        //   reading goes UP on the banner: ON above OFF. Goes DOWN: ON below OFF
#define USE_BANNER      1
#define BANNER2_PORT    PORTX           // 2nd banner sensor, right under the first one
#define BANNER2_PIN     PIN4
#define USE_BANNER2     0               // 1 = both banner sensors must see it (a reflection hits only one). 0 = top one only

// Track wire detector (its light on = output LOW). Checked right before firing at a tower
#define USE_TRACKWIRE   0               // 1 = no track wire at the shooting spot = not a tower, no shot
#define TW_AD_PIN       AD_PORTV5

// 2 kHz opponent beacon detector (one, hooded, facing forward)
#define USE_OPP         0               // 1 = shoot only obstacles the beacon sees. 0 = no detector: shoot every obstacle
#define OPP_DIGITAL     1               // 1 = digital detector (OPP_PORT/OPP_PIN). 0 = analog signal (OPP_AD_PIN)
#define OPP_PORT        PORTY           // digital detector output
#define OPP_PIN         PIN11
#define OPP_ACTIVE_HIGH 1               // 1 = HIGH when it sees the opponent
#define OPP_AD_PIN      AD_PORTV3       // analog detector signal, 3.3 V max
#define OPP_SEEN_BELOW  500             // A/D reading (0-1023 = 0-3.3 V) below this = opponent seen (signal drops)
#define OPP_CLEAR_ABOVE 500             // above this = gone. In between keeps the last answer

// 0 = not connected / not used: reads "nothing" so floating pins can't cause events
#define USE_BUMPERS     0               // 0 = lasers are the bumpers
#define USE_BALL_SENSOR 0               // 0 = feed by time instead (FEED_PULSE_MS)

// Debug
#define DEBUG_SENSORS   1               // 1 = print lasers, heading and ESP32 link 4 times a second

#endif