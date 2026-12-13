#ifndef BUZZER_STATUS_H
#define BUZZER_STATUS_H

#include "common.h"

void BUZZER_STATUS_Init(void);

void BUZZER_STATUS_Update(
    TemperatureState temperature_status
);

#endif