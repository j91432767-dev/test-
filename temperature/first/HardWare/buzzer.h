#ifndef __BUZZER_H
#define __BUZZER_H
#include "stm32f1xx_hal.h"

void Buzzer_Init(void);



void Buzzer_Control(uint8_t state);

#endif
