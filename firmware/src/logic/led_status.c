#include "led_status.h"

/* 현재 LED 상태 */
static RGB_LED_Color current_color = RGB_GREEN;

/* 점멸 상태 */
static uint8_t blink_state = 1;

/* 점멸 시간 누적 */
static uint16_t blink_elapsed_ms = 0;

/* 이전 LED 상태 */
static RGB_LED_Color previous_color = RGB_GREEN;


/* 초기화 */
void LED_STATUS_Init(void)
{
    current_color = RGB_GREEN;
    previous_color = RGB_GREEN;

    blink_state = 1;
    blink_elapsed_ms = 0;

    RGB_LED_SetColor(RGB_GREEN);
}


/* LED 상태 판정 */
RGB_LED_Color LED_STATUS_Update(
    OccupancyState occupancy_status,
    TemperatureState temperature_status
)
{
    RGB_LED_Color target_color;
    uint8_t blink_required = 0;

    /*
     * 1. 화재 위험
     */
    if (temperature_status == TEMP_DANGER)
    {
        target_color = RGB_RED;
        blink_required = 1;
    }

    /*
     * 2. 화재 우려
     */
    else if (temperature_status == TEMP_WARNING)
    {
        target_color = RGB_RED;
    }

    /*
     * 3. 탑승자 감지
     */
    else if (occupancy_status == OCCUPANCY_OCCUPANT)
    {
        target_color = RGB_BLUE;
        blink_required = 1;
    }

    /*
     * 4. 물체 감지
     */
    else if (occupancy_status == OCCUPANCY_OBJECT)
    {
        target_color = RGB_BLUE;
    }

    /*
     * 5. 센서 확인 필요
     */
    else if (occupancy_status == OCCUPANCY_CHECK)
    {
        target_color = RGB_YELLOW;
    }

    /*
     * 6. 정상
     */
    else
    {
        target_color = RGB_GREEN;
    }

    /* 상태가 변경되면 점멸 초기화 */
    if (target_color != previous_color)
    {
        blink_state = 1;
        blink_elapsed_ms = 0;
        previous_color = target_color;
    }

    current_color = target_color;

    /* 점멸이 필요한 상태 */
    if (blink_required)
    {
        blink_elapsed_ms += US_SAMPLE_INTERVAL_MS;

        if (blink_elapsed_ms >= LED_BLINK_INTERVAL_MS)
        {
            blink_elapsed_ms = 0;
            blink_state = !blink_state;
        }

        if (blink_state)
        {
            return current_color;
        }
        else
        {
            return RGB_OFF;
        }
    }

    /* 일반 색상 출력 */
    blink_state = 1;
    blink_elapsed_ms = 0;

    return current_color;
}