#include "collision_status.h"
#include "drivers/sensors/collision.h"

/* 현재 충돌 상태 */
static CollisionState current_status = COLLISION_NORMAL;


/* 초기화 */
void COLLISION_STATUS_Init(void)
{
    current_status = COLLISION_NORMAL;
}


/* 충돌 상태 갱신 */
CollisionState COLLISION_STATUS_Update(void)
{
    /* 충돌 이벤트 발생 여부 확인 */
    if (COLLISION_GetEvent())
    {
        current_status = COLLISION_DETECTED;
    }

    return current_status;
}


/* 현재 상태 반환 */
CollisionState COLLISION_STATUS_Get(void)
{
    return current_status;
}


/* 충돌 상태 초기화 */
void COLLISION_STATUS_Reset(void)
{
    current_status = COLLISION_NORMAL;
}