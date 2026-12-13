
#include "common.h"
#include "drivers.h"

static void LCD_PrintText(const char *str)
{
    while (*str)
    {
        LCD_CHAR((uint8_t)*str++);
    }
}


static void LCD_PrintNumber(uint16_t value)
{
    char digits[5];
    uint8_t i = 0;

    do
    {
        digits[i++] = '0' + (value % 10);
        value /= 10;
    }
    while (value > 0 && i < 5);

    while (i > 0)
    {
        LCD_CHAR(digits[--i]);
    }
}


int main(void)
{
    uint16_t distance_tenths = 0;

    uint8_t pir_state;

    US_Status us_status;

    /* 초음파 센서 내부 필터 상태 */
    OccupancyFilterStatus us_filter_status;

    /* 최종 센서 융합 상태 */
    OccupancyState occupancy_state;
    SystemMode system_mode = SYSTEM_MODE_MONITORING;
    
    uint16_t temperature_tenths_c = 0;
    TemperatureState temperature_status = TEMP_NORMAL;

    CollisionState collision_status = COLLISION_NORMAL;

    uint8_t door_closed;

    uint16_t ignition_adc;
    uint16_t ignition_voltage_mV;

    LCD_Init();

    US_Init();
    PIR_Init();
    TEMP_Init();
    COLLISION_Init();
    RGB_LED_Init();
    BUZZER_Init();

    Occupancy_Init();
    TEMP_STATUS_Init();
    COLLISION_STATUS_Init();
    DOOR_Init();
    IGNITION_Init();
    LED_STATUS_Init();
    BUZZER_STATUS_Init();

    /* 전역 인터럽트 활성화 */
    sei();

    PCMON_Init();

    LCD_Clear();

    while (1)
    {
        /* 센서 측정 */
        us_status = US_ReadDistance(&distance_tenths);
        pir_state = PIR_Read();
        /* 온도 측정 */
        temperature_tenths_c = TEMP_ReadTenthsC();

       /* 시동 스위치 ADC 측정 */
        ignition_adc = IGNITION_ReadADC();

        ignition_voltage_mV =
            ((uint32_t)ignition_adc * IGNITION_ADC_REFERENCE_MV + 511UL)
            / 1023UL;
        /* 초음파 센서 자체 감지 필터 */
        us_filter_status = Occupancy_Update(us_status, distance_tenths);
        /* 온도 상태 판정 */
        temperature_status = TEMP_STATUS_Update(temperature_tenths_c);
        /* 충돌 상태 판정 */
        collision_status = COLLISION_STATUS_Update();

        door_closed = DOOR_ReadClosed();

        /* 초음파 + PIR 센서 융합 */
        occupancy_state =
            Occupancy_Classify(
                us_status,
                us_filter_status,
                pir_state
            );

        /* RGB LED 상태 갱신 */
        RGB_LED_SetColor(
            LED_STATUS_Update(
                occupancy_state,
                temperature_status
            )
        );

        /* 부저 상태 갱신 */
        BUZZER_STATUS_Update(temperature_status);

        /* 첫 번째 줄: 초음파 거리 */
        LCD_Pos(0, 0);

        if (us_status == US_OK)
        {
            LCD_PrintText("US: ");

            LCD_PrintNumber(distance_tenths / 10);

            LCD_CHAR('.');

            LCD_CHAR('0' + (distance_tenths % 10));

            LCD_PrintText(" cm   ");
        }
        else if (us_status == US_NO_ECHO)
        {
            LCD_PrintText("US: NO ECHO     ");
        }
        else
        {
            LCD_PrintText("US: ECHO STUCK  ");
        }


        /* 두 번째 줄: 최종 점유 상태 */
        LCD_Pos(1, 0);

        switch (occupancy_state)
        {
            case OCCUPANCY_NORMAL:

                LCD_PrintText("OCC: NORMAL     ");

                break;


            case OCCUPANCY_OBJECT:

                LCD_PrintText("OCC: OBJECT     ");

                break;


            case OCCUPANCY_OCCUPANT:

                LCD_PrintText("OCC: OCCUPANT   ");

                break;


            case OCCUPANCY_CHECK:

                LCD_PrintText("OCC: CHECK ");

                LCD_PrintNumber(
                    Occupancy_GetElapsedTime()
                );

                LCD_PrintText("ms");

                break;


            default:

                LCD_PrintText("OCC: ERROR      ");

                break;
        }


        /* PC 모니터 */
      PCMON_Update(
    system_mode,
    occupancy_state,
    us_status,
    distance_tenths,
    pir_state,
    temperature_tenths_c,
    temperature_status,
    collision_status,
    door_closed,
    ignition_adc,
    ignition_voltage_mV
);
        _delay_ms(US_SAMPLE_INTERVAL_MS);
    }
}
