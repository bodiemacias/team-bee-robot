// Distance.h - sensor data from the ESP32 (3 lasers + gyro heading) over UART2
#ifndef DISTANCE_H
#define DISTANCE_H

#include <stdint.h>

#define LASER_L        0
#define LASER_C        1
#define LASER_R        2
#define LASER_NONE_MM  9999   // no valid reading
#define LASER_AHEAD_MM 130    // robot center to the center laser
#define LASER_SIDE_MM  100    // left / right lasers sit this far to the side of the center one
#define LASER_R_AHEAD  0      // 1 = right laser points forward like the others. 0 = points right, at the banner sensors:
                              //     Laser_GetMM(LASER_R) reads "nothing" (only center and left look ahead), use Laser_SideMM()

void     Distance_Init(void);
void     Distance_Update(void);          // parse received bytes; called by CheckDistance()
uint8_t  Distance_DataOK(void);          // 1 if a line arrived in the last DATA_TIMEOUT_MS
uint16_t Distance_GetCM(void);           // center laser in cm (shooter table, stop distance)
uint16_t Laser_GetMM(uint8_t which);     // LASER_L / LASER_C / LASER_R, in mm (looking ahead)
uint16_t Laser_FreshMM(uint8_t which);   // Laser_GetMM, but a frozen laser (same number for 1 s) reads LASER_NONE_MM
uint16_t Laser_SideMM(void);             // right laser pointing right (LASER_R_AHEAD 0), in mm
int32_t  Heading_GetX10(void);           // tenths of a degree since ESP32 startup, right = +

#endif