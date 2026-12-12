#ifndef OCCUPANCY_H
#define OCCUPANCY_H

#include "common.h"
#include "drivers/sensors/ultrasonic.h"

typedef enum
{
    OCC_FILTER_CLEAR = 0,
    OCC_FILTER_CANDIDATE,
    OCC_FILTER_CONFIRMED
} OccupancyFilterStatus;

void Occupancy_Init(void);

OccupancyFilterStatus Occupancy_Update(
    US_Status us_status,
    uint16_t distance_tenths_cm
);

uint16_t Occupancy_GetElapsedTime(void);

#endif