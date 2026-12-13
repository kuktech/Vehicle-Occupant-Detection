#ifndef COLLISION_STATUS_H
#define COLLISION_STATUS_H

#include "common.h"

/* 충돌 상태 초기화 */
void COLLISION_STATUS_Init(void);

/* 충돌 상태 갱신 */
CollisionState COLLISION_STATUS_Update(void);

/* 현재 충돌 상태 반환 */
CollisionState COLLISION_STATUS_Get(void);

/* 충돌 상태 초기화 명령 */
void COLLISION_STATUS_Reset(void);

#endif