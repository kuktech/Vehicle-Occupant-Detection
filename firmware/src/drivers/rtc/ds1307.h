#ifndef DS1307_H
#define DS1307_H

#include "common.h"

typedef struct
{
    uint8_t hour;
    uint8_t minute;
    uint8_t second;

} RTC_Time;

void DS1307_Init(void);

uint8_t DS1307_SetTime(RTC_Time *time);
uint8_t DS1307_GetTime(RTC_Time *time);

#endif