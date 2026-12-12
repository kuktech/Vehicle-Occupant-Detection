#ifndef ULTRASONIC_H
#define ULTRASONIC_H

#include "common.h"

typedef enum
{
    US_OK,
    US_NO_ECHO,
    US_ECHO_STUCK
} US_Status;

void US_Init(void);

US_Status US_ReadDistance(uint16_t *distance_tenths_cm);

#endif