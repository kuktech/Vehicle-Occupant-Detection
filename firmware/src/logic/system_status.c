#include "system_status.h"

/* 현재 시동 상태 */
static IgnitionState ignition_state = IGNITION_UNKNOWN;

/* 현재 시스템 모드 */
static SystemMode system_mode = SYSTEM_MODE_UNKNOWN;


/* 초기화 */
void SYSTEM_STATUS_Init(void)
{
    ignition_state = IGNITION_UNKNOWN;
    system_mode = SYSTEM_MODE_UNKNOWN;
}


/* 시동 상태, 차량 문 상태, 예약 시간으로 시스템 모드 판정 */
SystemMode SYSTEM_STATUS_Update(
    IgnitionState ignition,
    uint8_t door_closed,
    uint8_t schedule_allowed
)
{
    /*
     * 시동 상태 갱신
     * UNKNOWN은 기존 상태 유지
     */
    if (ignition != IGNITION_UNKNOWN)
    {
        ignition_state = ignition;
    }

    /* 시동 ON: 운전모드 */
    if (ignition_state == IGNITION_ON)
    {
        system_mode = SYSTEM_MODE_DRIVING;
    }

    /* 시동 OFF + 문 열림: 대기모드 */
    else if (ignition_state == IGNITION_OFF &&
             door_closed == 0)
    {
        system_mode = SYSTEM_MODE_STANDBY;
    }

    /*
     * 시동 OFF + 문 닫힘 + 예약 시간 허용
     * 감시모드
     */
    else if (ignition_state == IGNITION_OFF &&
             door_closed == 1 &&
             schedule_allowed == 1)
    {
        system_mode = SYSTEM_MODE_MONITORING;
    }

    /*
     * 시동 OFF + 문 닫힘 + 예약 시간 불허
     * 대기모드
     */
    else if (ignition_state == IGNITION_OFF &&
             door_closed == 1 &&
             schedule_allowed == 0)
    {
        system_mode = SYSTEM_MODE_STANDBY;
    }

    else
    {
        system_mode = SYSTEM_MODE_UNKNOWN;
    }

    return system_mode;
}


/* 현재 시동 상태 반환 */
IgnitionState SYSTEM_STATUS_GetIgnition(void)
{
    return ignition_state;
}


/* 현재 시스템 모드 반환 */
SystemMode SYSTEM_STATUS_GetMode(void)
{
    return system_mode;
}