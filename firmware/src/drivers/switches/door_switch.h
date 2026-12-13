#ifndef DOOR_SWITCH_H
#define DOOR_SWITCH_H

#include "common.h"

/* 차량 문 스위치 초기화 */
void DOOR_Init(void);

/* 차량 문 닫힘 상태 반환 */
uint8_t DOOR_ReadClosed(void);

#endif