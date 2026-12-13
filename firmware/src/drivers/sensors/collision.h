#ifndef COLLISION_H
#define COLLISION_H

#include "common.h"

/* 충돌센서 초기화 */
void COLLISION_Init(void);

/* 인터럽트에서 발생한 충돌 이벤트 확인 */
uint8_t COLLISION_GetEvent(void);

void COLLISION_Enable(void);
void COLLISION_Disable(void);
void COLLISION_ClearEvent(void);

#endif