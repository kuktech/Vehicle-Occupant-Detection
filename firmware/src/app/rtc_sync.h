#ifndef RTC_SYNC_H
#define RTC_SYNC_H

#include "common.h"

void RTC_SYNC_Init(void);
void RTC_SYNC_Task(void);

void RTC_SYNC_SendMode(SystemMode mode);

uint8_t RTC_SYNC_ConsumeSeatAck(void);
uint8_t RTC_SYNC_ConsumeCollisionAck(void);
#endif