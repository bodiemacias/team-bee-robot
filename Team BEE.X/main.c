#include <BOARD.h>
#include <xc.h>
#include <stdio.h>
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "IO_Ports.h"

void main(void){
    
    
    ES_Return_t ErrorType;
    //IO_PortsSetPortOutputs(PORTY, PIN7);
    //IO_PortsSetPortOutputs(PORTZ, PIN4);
   // IO_PortsSetPortBits(PORTY, PIN7);
    //IO_PortsSetPortBits(PORTZ, PIN4);
    
    BOARD_Init();
    printf("Robot starting\r\n");

    // Hardware setup is done in each service's Init

    ErrorType = ES_Initialize();
    if (ErrorType == Success) {
        ErrorType = ES_Run();          // does not return unless there is an error
    }

    switch (ErrorType) {
    case FailedPointer:
        printf("Failed on NULL pointer\r\n");
        break;
    case FailedInit:
        printf("Failed initialization\r\n");
        break;
    default:
        printf("Other failure: %d\r\n", ErrorType);
        break;
    }
    for (;;) {
        ;
    }
}
