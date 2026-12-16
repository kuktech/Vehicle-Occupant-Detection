#ifndef SCHEDULE_SYNC_H
#define SCHEDULE_SYNC_H

#include "common.h"

typedef struct
{
    uint8_t enabled;

    uint8_t start_hour;
    uint8_t start_minute;

    uint8_t end_hour;
    uint8_t end_minute;

} ScheduleConfig;

void SCHEDULE_SYNC_Init(void);

uint8_t SCHEDULE_SYNC_Save(
    const ScheduleConfig *config
);

uint8_t SCHEDULE_SYNC_Load(
    ScheduleConfig *config
);

uint8_t SCHEDULE_SYNC_Get(
    ScheduleConfig *config
);

/* 현재 시각이 예약 감시 시간에 포함되는지 판정 */
uint8_t SCHEDULE_SYNC_IsWithinTime(
    uint8_t hour,
    uint8_t minute
);

#endif