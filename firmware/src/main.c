#include "common.h"
#include "drivers.h"


/* LCD 문자열 출력 */
static void LCD_PrintText(const char *str)
{
    while (*str)
    {
        LCD_CHAR((uint8_t)*str++);
    }
}


/* LCD 숫자 출력 */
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


/* LCD 시스템 모드 출력 */
static void LCD_DisplayMode(SystemMode mode)
{
    LCD_Clear();
    LCD_Pos(0, 0);

    switch (mode)
    {
        case SYSTEM_MODE_DRIVING:
            LCD_PrintText("DRIVING MODE");
            break;

        case SYSTEM_MODE_STANDBY:
            LCD_PrintText("STANDBY MODE");
            break;

        case SYSTEM_MODE_MONITORING:
            LCD_PrintText("MONITORING");
            break;

        default:
            LCD_PrintText("MODE UNKNOWN");
            break;
    }
}


/* 감시모드 진입 초기화 */
static void MONITORING_Start(void)
{
    /* 점유 상태 초기화 */
    Occupancy_Init();

    /* 온도 상태 초기화 */
    TEMP_STATUS_Init();

    /* 충돌 상태 초기화 */
    COLLISION_STATUS_Init();

    /* LED 상태 초기화: 초록색 */
    LED_STATUS_Init();

    /* 부저 상태 초기화 */
    BUZZER_STATUS_Init();

    /* 충돌 이벤트 초기화 */
    COLLISION_ClearEvent();

    /* 충돌센서 인터럽트 활성화 */
    COLLISION_Enable();
}


/* 감시모드 종료 */
static void MONITORING_Stop(void)
{
    /* 충돌센서 인터럽트 비활성화 */
    COLLISION_Disable();

    /* RGB LED OFF */
    RGB_LED_SetColor(RGB_OFF);

    /* 부저 정지 */
    BUZZER_Stop();

    /* 충돌 이벤트 제거 */
    COLLISION_ClearEvent();
}


int main(void)
{
    uint16_t distance_tenths = 0;
    uint16_t temperature_tenths_c = 0;

    uint8_t pir_state = 0;
    uint8_t door_closed = 0;

    US_Status us_status = US_NO_ECHO;
    OccupancyFilterStatus us_filter_status = OCC_FILTER_CLEAR;

    OccupancyState occupancy_state = OCCUPANCY_NORMAL;
    TemperatureState temperature_status = TEMP_NORMAL;
    CollisionState collision_status = COLLISION_NORMAL;

    SystemMode system_mode = SYSTEM_MODE_UNKNOWN;
    SystemMode previous_mode = SYSTEM_MODE_UNKNOWN;

    IgnitionState ignition_state = IGNITION_UNKNOWN;

    /* 마지막으로 앱에 전송한 상태 */
    OccupancyState sent_occupancy_state = OCCUPANCY_NORMAL;
    TemperatureState sent_temperature_status = TEMP_NORMAL;
    CollisionState sent_collision_status = COLLISION_NORMAL;

    /* 하드웨어 초기화 */
    LCD_Init();

    US_Init();
    PIR_Init();
    TEMP_Init();
    COLLISION_Init();

    RGB_LED_Init();
    BUZZER_Init();

    DOOR_Init();
    IGNITION_Init();

    /* 시스템 로직 초기화 */
    SYSTEM_STATUS_Init();

    Occupancy_Init();
    TEMP_STATUS_Init();
    COLLISION_STATUS_Init();

    LED_STATUS_Init();
    BUZZER_STATUS_Init();

    /* RTC 초기화 */
    DS1307_Init();
    /* HC-06 초기화 */
    HC06_Init();
    /* RTC 시간 동기화 모듈 초기화 */
    RTC_SYNC_Init();

    /* 전역 인터럽트 활성화 */
    sei();

    /* PC 모니터 초기화 */
    PCMON_Init();

    LCD_Clear();


    while (1)
    {
        /*
         * 1. 시스템 모드 판별
         */

        ignition_state = IGNITION_ReadState();
        door_closed = DOOR_ReadClosed();
       

        system_mode =
            SYSTEM_STATUS_Update(
                ignition_state,
                door_closed
            );
        /* 스마트폰 RTC 시간 동기화 처리 */
        RTC_SYNC_Task();

        /* PC 모니터에 시스템 상태 갱신 */
        PCMON_UpdateSystemStatus(
            system_mode,
            SYSTEM_STATUS_GetIgnition(),
            door_closed
        );


       /*
 * 2. 시스템 모드 변경 확인
 */

        if (system_mode != previous_mode)
        {
            /* 기존 감시모드 종료 */
            if (previous_mode == SYSTEM_MODE_MONITORING)
            {
                MONITORING_Stop();

                occupancy_state = OCCUPANCY_NORMAL;
                temperature_status = TEMP_NORMAL;
                collision_status = COLLISION_NORMAL;
            }

            /* 새로운 감시모드 진입 */
            if (system_mode == SYSTEM_MODE_MONITORING)
            {
                MONITORING_Start();

                occupancy_state = OCCUPANCY_NORMAL;
                temperature_status = TEMP_NORMAL;
                collision_status = COLLISION_NORMAL;
            }

            /* 모드 표시 */
            LCD_DisplayMode(system_mode);

            /* 변경된 시스템 상태 전송 */
            RTC_SYNC_SendStatus(
                occupancy_state,
                temperature_tenths_c,
                temperature_status,
                collision_status
            );

            /* 마지막 전송 상태 저장 */
            sent_occupancy_state = occupancy_state;
            sent_temperature_status = temperature_status;
            sent_collision_status = collision_status;

            previous_mode = system_mode;
        }


        /*
         * 3. 감시모드가 아닌 경우
         */

        if (system_mode != SYSTEM_MODE_MONITORING)
        {
            RGB_LED_SetColor(RGB_OFF);
            BUZZER_Stop();

            RTC_SYNC_Task();

            _delay_ms(US_SAMPLE_INTERVAL_MS);

            continue;
        }

        /*
         * 4. 감시모드 센서 측정
         */

        /* 초음파 */
        us_status =
            US_ReadDistance(&distance_tenths);

        /* PIR */
        pir_state = PIR_Read();

        /* 온도 */
        temperature_tenths_c =
            TEMP_ReadTenthsC();


        /*
         * 5. 센서 상태 판정
         */

        /* 초음파 필터 */
        us_filter_status =
            Occupancy_Update(
                us_status,
                distance_tenths
            );

        /* 온도 상태 */
        temperature_status =
            TEMP_STATUS_Update(
                temperature_tenths_c
            );

        /* 충돌 상태 */
        collision_status =
            COLLISION_STATUS_Update();


        /*
         * 6. 초음파 + PIR 센서 융합
         */

        occupancy_state =
            Occupancy_Classify(
                us_status,
                us_filter_status,
                pir_state
            );


        /*
         * 7. RGB LED 출력
         */

        RGB_LED_SetColor(
            LED_STATUS_Update(
                occupancy_state,
                temperature_status
            )
        );


        /*
         * 8. 부저 출력
         */

        BUZZER_STATUS_Update(
            temperature_status
        );


        /*
         * 9. LCD 출력
         */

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

        /*
        * 9-1. 앱 상태 변경 감지 및 전송
        */

        if (occupancy_state != sent_occupancy_state ||
            temperature_status != sent_temperature_status ||
            collision_status != sent_collision_status)
        {
            RTC_SYNC_SendStatus(
                occupancy_state,
                temperature_tenths_c,
                temperature_status,
                collision_status
            );

            /* 마지막 전송 상태 갱신 */
            sent_occupancy_state = occupancy_state;
            sent_temperature_status = temperature_status;
            sent_collision_status = collision_status;
        }

        /*
         * 10. PC 모니터
         */

        PCMON_Update(occupancy_state,
            us_status,
            distance_tenths,
            pir_state,
            temperature_tenths_c,
            temperature_status,
            collision_status
        );


        _delay_ms(US_SAMPLE_INTERVAL_MS);
    }
}