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


/* 시동 상태 판정 */
static void SYSTEM_STATUS_UpdateIgnition(uint16_t adc_value)
{
    /* 시동 ON */
    if (adc_value >= IGNITION_ADC_ON_THRESHOLD)
    {
        ignition_state = IGNITION_ON;
    }

    /* 시동 OFF */
    else if (adc_value <= IGNITION_ADC_OFF_THRESHOLD)
    {
        ignition_state = IGNITION_OFF;
    }

    /*
     * 21~999 구간:
     * 노이즈 또는 순간적인 변동으로 간주
     * 기존 시동 상태 유지
     */
}


/* 시스템 모드 판정 */
SystemMode SYSTEM_STATUS_Update(
    uint16_t ignition_adc,
    uint8_t door_closed
)
{
    SYSTEM_STATUS_UpdateIgnition(ignition_adc);

    /* 시동 ON: 운전모드 */
    if (ignition_state == IGNITION_ON)
    {
        system_mode = SYSTEM_MODE_DRIVING;
    }

    /* 시동 OFF + 문 닫힘: 감시모드 */
    else if (ignition_state == IGNITION_OFF &&
             door_closed == 1)
    {
        system_mode = SYSTEM_MODE_MONITORING;
    }

    /* 시동 OFF + 문 열림: 대기모드 */
    else if (ignition_state == IGNITION_OFF &&
             door_closed == 0)
    {
        system_mode = SYSTEM_MODE_STANDBY;
    }

    /* 시동 상태 미확정 */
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