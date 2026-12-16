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

#endif