#ifndef IGNITION_SWITCH_H
#define IGNITION_SWITCH_H

#include "common.h"

/* 시동 스위치 초기화 */
void IGNITION_Init(void);

/* 시동 상태 반환 */
IgnitionState IGNITION_ReadState(void);

#endif