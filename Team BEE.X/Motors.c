// Motors.c - L298 driver. ENA/ENB = speed (PWM), IN1-IN4 = direction. Pins in Pins.h.
#include "BOARD.h"
#include "Pins.h"
#include "Motors.h"

// Wheel trim, added to every speed in the same direction (0 stays 0)
#define LEFT_TRIM   4
#define RIGHT_TRIM  0       // drifts left: raise this. Drifts right: lower it (or raise LEFT_TRIM)

typedef struct {
    uint16_t pwm;
    uint8_t portA; uint16_t pinA;     // HIGH for forward
    uint8_t portB; uint16_t pinB;     // HIGH for reverse
    uint8_t flip;
} Motor_t;

static const Motor_t LeftMotor  = { LEFT_EN_PWM,  LEFT_IN1_PORT,  LEFT_IN1_PIN,  LEFT_IN2_PORT,  LEFT_IN2_PIN,  LEFT_FLIP };
static const Motor_t RightMotor = { RIGHT_EN_PWM, RIGHT_IN3_PORT, RIGHT_IN3_PIN, RIGHT_IN4_PORT, RIGHT_IN4_PIN, RIGHT_FLIP };

static void SetOne(const Motor_t *m, int8_t speed){
    if (m->flip) speed = -speed;
    if (speed > 100) speed = 100;
    if (speed < -100) speed = -100;

    if (speed >= 0) {                 // forward
        IO_PortsSetPortBits(m->portA, m->pinA);
        IO_PortsClearPortBits(m->portB, m->pinB);
    } else {                          // reverse, then use magnitude
        IO_PortsClearPortBits(m->portA, m->pinA);
        IO_PortsSetPortBits(m->portB, m->pinB);
        speed = -speed;
    }
    PWM_SetDutyCycle(m->pwm, (unsigned int) speed * MAX_PWM / 100);   // percent -> 0-1000
}

void Motors_Init(void){
    PWM_Init();
    PWM_SetFrequency(PWM_1KHZ);
    PWM_AddPins(LEFT_EN_PWM | RIGHT_EN_PWM);
    IO_PortsSetPortOutputs(LEFT_IN1_PORT,  LEFT_IN1_PIN);
    IO_PortsSetPortOutputs(LEFT_IN2_PORT,  LEFT_IN2_PIN);
    IO_PortsSetPortOutputs(RIGHT_IN3_PORT, RIGHT_IN3_PIN);
    IO_PortsSetPortOutputs(RIGHT_IN4_PORT, RIGHT_IN4_PIN);
    Motors_Stop();
}

static int8_t Trim(int8_t speed, int8_t trim){
    int16_t s = speed;
    if (s > 0) s += trim;
    else if (s < 0) s -= trim;
    if (s > 100) s = 100;
    if (s < -100) s = -100;
    return (int8_t)s;
}

void Motors_Set(int8_t left, int8_t right){
    SetOne(&LeftMotor, Trim(left, LEFT_TRIM));
    SetOne(&RightMotor, Trim(right, RIGHT_TRIM));
}

void Motors_Stop(void){
    Motors_Set(0, 0);
}