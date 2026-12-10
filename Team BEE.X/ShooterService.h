#ifndef SHOOTERSERVICE_H
#define SHOOTERSERVICE_H

#include "ES_Configure.h"
#include "ES_Framework.h"

uint8_t InitShooterService(uint8_t Priority);
uint8_t PostShooterService(ES_Event ThisEvent);
ES_Event RunShooterService(ES_Event ThisEvent);

uint8_t Shooter_Ammo(void);         // balls left
void    Shooter_Reload(void);       // ball count back to AMMO_START (shooting tests)

#endif
