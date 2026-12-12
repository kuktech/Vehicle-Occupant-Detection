#include "occupancy.h"

static uint16_t candidate_elapsed_ms = 0;

static OccupancyFilterStatus occupancy_status = OCC_FILTER_CLEAR;

static uint8_t detection_latched = 0;
static OccupancyState latched_state = OCCUPANCY_NORMAL;

/* 점유 감지 필터 초기화 */
void Occupancy_Init(void)
{
    candidate_elapsed_ms = 0;
    occupancy_status = OCC_FILTER_CLEAR;

    detection_latched = 0;
    latched_state = OCCUPANCY_NORMAL;
}


/* 초음파 감지 유효 시간 판정 */
OccupancyFilterStatus Occupancy_Update(
    US_Status us_status,
    uint16_t distance_tenths_cm
)
{
    uint16_t distance_difference;

    /* 이미 감지가 확정된 경우 유지 */
    if (occupancy_status == OCC_FILTER_CONFIRMED)
    {
        return occupancy_status;
    }

    /* 측정 오류는 유효한 감지 데이터로 사용하지 않음 */
    if (us_status != US_OK)
    {
        candidate_elapsed_ms = 0;
        occupancy_status = OCC_FILTER_CLEAR;

        return occupancy_status;
    }

    /* 기준거리보다 가까워졌는지 확인 */
    if (distance_tenths_cm < US_BASELINE_DISTANCE_TENTHS_CM)
    {
        distance_difference =
            US_BASELINE_DISTANCE_TENTHS_CM - distance_tenths_cm;
    }
    else
    {
        distance_difference = 0;
    }

    /* 감지 임계거리 이상 감소했는지 확인 */
    if (distance_difference >= US_DETECTION_THRESHOLD_TENTHS_CM)
    {
        /* 감지 후보 시간 누적 */
        if (candidate_elapsed_ms < US_DETECTION_VALID_TIME_MS)
        {
            candidate_elapsed_ms += US_SAMPLE_INTERVAL_MS;
        }

        /* 감지 유효 시간 충족 */
        if (candidate_elapsed_ms >= US_DETECTION_VALID_TIME_MS)
        {
            candidate_elapsed_ms = US_DETECTION_VALID_TIME_MS;
            occupancy_status = OCC_FILTER_CONFIRMED;
        }
        else
        {
            occupancy_status = OCC_FILTER_CANDIDATE;
        }
    }
    else
    {
        /* 임계거리 조건이 끊기면 시간 초기화 */
        candidate_elapsed_ms = 0;
        occupancy_status = OCC_FILTER_CLEAR;
    }

    return occupancy_status;
}


/* 현재 감지 후보 지속 시간 반환 */
uint16_t Occupancy_GetElapsedTime(void)
{
    return candidate_elapsed_ms;
}


/* 초음파 + PIR 센서 융합 판정 */

/* 초음파 + PIR 센서 융합 판정 */
OccupancyState Occupancy_Classify(
    US_Status us_status,
    OccupancyFilterStatus us_filter_status,
    uint8_t pir_detected
)
{
    /* 이미 감지 결과가 확정된 경우 */
    if (detection_latched)
    {
        /*
         * OBJECT 판정 이후 PIR이 감지되면
         * OCCUPANT로 상태 승격
         */
        if (latched_state == OCCUPANCY_OBJECT &&
            pir_detected == 1)
        {
            latched_state = OCCUPANCY_OCCUPANT;
        }

        /* 기존 최종 판정 유지 */
        return latched_state;
    }

    /* PIR 감지 시 탑승자 판정 */
    if (pir_detected == 1)
    {
        latched_state = OCCUPANCY_OCCUPANT;
        detection_latched = 1;

        return latched_state;
    }

    /* 초음파 측정 오류 */
    if (us_status != US_OK)
    {
        return OCCUPANCY_CHECK;
    }

    /* 초음파 감지 확정: 물체 판정 */
    if (us_filter_status == OCC_FILTER_CONFIRMED)
    {
        latched_state = OCCUPANCY_OBJECT;
        detection_latched = 1;

        return latched_state;
    }

    /* 초음파 감지 후보 */
    if (us_filter_status == OCC_FILTER_CANDIDATE)
    {
        return OCCUPANCY_CHECK;
    }

    /* 두 센서 모두 미감지 */
    return OCCUPANCY_NORMAL;
}


void Occupancy_ResetDetection(void)
{
    detection_latched = 0;
    latched_state = OCCUPANCY_NORMAL;

    candidate_elapsed_ms = 0;
    occupancy_status = OCC_FILTER_CLEAR;
}