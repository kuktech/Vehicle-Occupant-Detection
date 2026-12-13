#ifndef BUZZER_H
#define BUZZER_H

#include "common.h"

void BUZZER_Init(void);
void BUZZER_StartTone(uint16_t frequency);
void BUZZER_Stop(void);

#endif