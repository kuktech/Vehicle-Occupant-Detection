#ifndef RTC_SYNC_H
#define RTC_SYNC_H

#include "common.h"

void RTC_SYNC_Init(void);
void RTC_SYNC_Task(void);

void RTC_SYNC_SendStatus(
    OccupancyState occupancy,
    uint16_t temperature,
    TemperatureState temp_status,
    CollisionState collision
);

#endif