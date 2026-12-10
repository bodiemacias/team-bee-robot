// Distance.c - receives "L,C,R,H\n" from the ESP32 on UART2 (RX = I/O shield X6)
//   L, C, R = laser distances in mm (9999 = no reading), H = heading x10 (right = +)
// Bytes are buffered by the UART2 RX interrupt; Distance_Update() parses complete lines.
#include <xc.h>
#include <sys/attribs.h>
#include "BOARD.h"
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "Distance.h"

#define DIST_BAUD        115200   // must match UNO_BAUD in the ESP32 code
#define MAX_CM           400      // returned when the center laser has no reading
#define DATA_TIMEOUT_MS  200      // no line for this long = link down
#define RX_SIZE          128      // ring buffer (power of 2)
#define NUM_FIELDS       4
#define GYRO_UPSIDE_DOWN 1         // to flip sign of gyro readings
#define LASER_FROZEN_MS  1000      // Laser_FreshMM: a laser stuck on the exact same number this long = frozen, counts as no reading

static volatile uint8_t rxBuf[RX_SIZE];
static volatile uint8_t rxHead = 0;
static uint8_t rxTail = 0;

static uint16_t laserMM[3] = { LASER_NONE_MM, LASER_NONE_MM, LASER_NONE_MM };
static uint32_t laserChangeMs[3];       // last time each laser's number changed
static int32_t headingX10 = 0;
static uint32_t lastLineTime = 0;
static uint8_t gotLine = 0;

// line parser state
static int32_t field[NUM_FIELDS];
static uint8_t fieldIdx = 0;
static int32_t acc = 0;
static uint8_t neg = 0, digits = 0, bad = 0;

void Distance_Init(void){
    U2MODE = 0;
    U2STA = 0;
    U2BRG = ((BOARD_GetPBClock() / 8 / DIST_BAUD) + 1) / 2 - 1;  // same rounding as serial.c
    U2STAbits.URXISEL = 0;        // interrupt on every received byte
    IPC8bits.U2IP = 3;            // below the console UART (4)
    IFS1bits.U2RXIF = 0;
    IEC1bits.U2RXIE = 1;
    U2STAbits.URXEN = 1;          // RX only; X3 (U2TX) stays a normal pin
    U2MODEbits.ON = 1;
}

void __ISR(_UART2_VECTOR, IPL3SOFT) IntUart2Handler(void){
    while (U2STAbits.URXDA) {
        rxBuf[rxHead] = U2RXREG;
        rxHead = (rxHead + 1) & (RX_SIZE - 1);
    }
    if (U2STAbits.OERR) U2STAbits.OERR = 0;
    IFS1bits.U2RXIF = 0;
}

static void ResetLine(void){
    fieldIdx = 0; acc = 0; neg = 0; digits = 0; bad = 0;
}

static void EndField(void){
    if (digits == 0 || fieldIdx >= NUM_FIELDS) { bad = 1; return; }
    field[fieldIdx++] = neg ? -acc : acc;
    acc = 0; neg = 0; digits = 0;
}

void Distance_Update(void){
    while (rxTail != rxHead) {
        char c = rxBuf[rxTail];
        rxTail = (rxTail + 1) & (RX_SIZE - 1);

        if (c >= '0' && c <= '9') {
            if (digits < 7) { acc = acc * 10 + (c - '0'); digits++; } else bad = 1;
        } else if (c == '-' && digits == 0) {
            neg = 1;
        } else if (c == ',') {
            EndField();
        } else if (c == '\n') {
            EndField();
            if (!bad && fieldIdx == NUM_FIELDS) {
                uint8_t i;
                uint32_t now = ES_Timer_GetTime();
                for (i = 0; i < 3; i++) {               // field 0, 1, 2 = L, C, R
                    if ((uint16_t)field[i] != laserMM[i]) laserChangeMs[i] = now;
                    laserMM[i] = (uint16_t)field[i];
                }
                headingX10 = GYRO_UPSIDE_DOWN ? -field[3] : field[3];
                lastLineTime = now;
                gotLine = 1;
            }
            ResetLine();
        } else if (c != '\r') {
            bad = 1;                // unexpected character: drop this line
        }
    }
}

uint8_t Distance_DataOK(void){
    return gotLine && (ES_Timer_GetTime() - lastLineTime < DATA_TIMEOUT_MS);
}

uint16_t Laser_GetMM(uint8_t which){
    if (which > LASER_R || !Distance_DataOK()) return LASER_NONE_MM;
    if (which == LASER_R && !LASER_R_AHEAD) return LASER_NONE_MM;   // points sideways now
    return laserMM[which];
}

// Same as Laser_GetMM, but a laser stuck on one number (frozen) reads as nothing there
uint16_t Laser_FreshMM(uint8_t which){
    uint16_t mm = Laser_GetMM(which);
    if (mm != LASER_NONE_MM && ES_Timer_GetTime() - laserChangeMs[which] > LASER_FROZEN_MS) return LASER_NONE_MM;
    return mm;
}

uint16_t Laser_SideMM(void){
    if (LASER_R_AHEAD || !Distance_DataOK()) return LASER_NONE_MM;
    return laserMM[LASER_R];
}

uint16_t Distance_GetCM(void){
    uint16_t mm = Laser_GetMM(LASER_C);
    if (mm == LASER_NONE_MM) return MAX_CM;
    return (mm / 10 > MAX_CM) ? MAX_CM : mm / 10;
}

int32_t Heading_GetX10(void){
    return headingX10;
}