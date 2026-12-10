#ifndef MOTORS_H
#define MOTORS_H

#include <stdint.h>

// -100 = full reverse, 0 = stop, +100 = full forward
void Motors_Init(void);
void Motors_Set(int8_t left, int8_t right);
void Motors_Stop(void);

#define BACK_SPEED  85      // backing up, positive

#endif