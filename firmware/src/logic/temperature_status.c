#include "temperature_status.h"

/* 현재 온도 상태 */
static TemperatureState current_status = TEMP_NORMAL;

/* 상태 변경 후보 */
static TemperatureState candidate_status = TEMP_NORMAL;

/* 후보 상태 유지 시간 */
static uint16_t candidate_elapsed_ms = 0;


/* 현재 온도에 따른 목표 상태 판정 */
static TemperatureState TEMP_STATUS_Classify(uint16_t temperature)
{
    if (temperature >= TEMP_DANGER_THRESHOLD_TENTHS_C)
    {
        return TEMP_DANGER;
    }

    if (temperature >= TEMP_WARNING_THRESHOLD_TENTHS_C)
    {
        return TEMP_WARNING;
    }

    return TEMP_NORMAL;
}


/* 초기화 */
void TEMP_STATUS_Init(void)
{
    current_status = TEMP_NORMAL;
    candidate_status = TEMP_NORMAL;
    candidate_elapsed_ms = 0;
}


/* 온도 상태 갱신 */
TemperatureState TEMP_STATUS_Update(uint16_t temperature_tenths_c)
{
    TemperatureState new_status;

    new_status = TEMP_STATUS_Classify(temperature_tenths_c);

    /* 현재 상태와 동일하면 후보 시간 초기화 */
    if (new_status == current_status)
    {
        candidate_status = current_status;
        candidate_elapsed_ms = 0;

        return current_status;
    }

    /* 상태 변경 후보가 달라지면 시간 초기화 */
    if (new_status != candidate_status)
    {
        candidate_status = new_status;
        candidate_elapsed_ms = 0;
    }

    /* 후보 상태 유지 시간 누적 */
    if (candidate_elapsed_ms < TEMP_STATUS_CONFIRM_TIME_MS)
    {
        candidate_elapsed_ms += TEMP_STATUS_SAMPLE_INTERVAL_MS;
    }

    /* 설정 시간 충족 시 상태 변경 */
    if (candidate_elapsed_ms >= TEMP_STATUS_CONFIRM_TIME_MS)
    {
        current_status = candidate_status;
        candidate_elapsed_ms = 0;
    }

    return current_status;
}


/* 현재 상태 반환 */
TemperatureState TEMP_STATUS_Get(void)
{
    return current_status;
}