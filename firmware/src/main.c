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

    /* 모터 정지 */
    MOTOR_Stop();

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

    RTC_Time rtc_time;

    ScheduleConfig schedule_config;

    uint8_t schedule_allowed = 1;

    /* 예약 시간 확인 주기 */
    uint16_t schedule_check_elapsed_ms = 1000;

    /* 하드웨어 초기화 */
    LCD_Init();

    US_Init();
    PIR_Init();
    TEMP_Init();
    COLLISION_Init();

    RGB_LED_Init();
    BUZZER_Init();
    MOTOR_Init();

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
    /* 이벤트 동기화 초기화 */
    EVENT_SYNC_Init();
    /* 예약 설정 EEPROM 초기화 및 로드 */
    SCHEDULE_SYNC_Init();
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

        /* 스마트폰 명령 및 예약 설정 수신 */
        RTC_SYNC_Task();

        /* 현재 예약 설정 가져오기 */
        SCHEDULE_SYNC_Get(&schedule_config);

        /*
        * 예약 기능 비활성화 또는 시작/종료 시간 동일
        * 시간 제한 없이 감시 허용
        */
        if (schedule_config.enabled == 0 ||
            (schedule_config.start_hour == schedule_config.end_hour &&
            schedule_config.start_minute == schedule_config.end_minute))
        {
            schedule_allowed = 1;

            /* 다음 예약 활성화 시 즉시 RTC 확인 */
            schedule_check_elapsed_ms = 1000;
        }

        /*
        * 예약 기능 활성화
        * 1초 주기로 RTC 시간 확인
        */
        else if (schedule_check_elapsed_ms >= 1000)
        {
            schedule_check_elapsed_ms = 0;

            /*
            * RTC 시간 읽기 성공
            */
            if (DS1307_GetTime(&rtc_time))
            {
                schedule_allowed =
                    SCHEDULE_SYNC_IsWithinTime(
                        rtc_time.hour,
                        rtc_time.minute
                    );
            }

            /*
            * RTC 읽기 실패
            * 예약 기능 활성화 상태에서는 감시 불허
            */
            else
            {
                schedule_allowed = 0;
            }
        }

        /* 최종 시스템 모드 판정 */
        system_mode =
            SYSTEM_STATUS_Update(
                ignition_state,
                door_closed,
                schedule_allowed
            );
        /* 스마트폰 RTC 시간 동기화 처리 */
        RTC_SYNC_Task();
        /* 뒷좌석 확인 명령에 따른 감지 상태 초기화 */
        if (RTC_SYNC_ConsumeSeatAck())
        {
            occupancy_state = OCCUPANCY_NORMAL;
            us_filter_status = OCC_FILTER_CLEAR;

            EVENT_SYNC_ResetSeat();
        }
        /* 충돌 확인 명령에 따른 감지 상태 초기화 */
        if (RTC_SYNC_ConsumeCollisionAck())
        {
            /* 충돌 인터럽트 이벤트 초기화 */
            COLLISION_ClearEvent();

            /* 충돌 상태 초기화 */
            COLLISION_STATUS_Reset();

            /* 메인 루프의 상태 변수 초기화 */
            collision_status = COLLISION_NORMAL;

            EVENT_SYNC_ResetCollision();
        }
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

            /* LCD 모드 표시 */
            LCD_DisplayMode(system_mode);

            /* 변경된 모드만 앱으로 즉시 전송 */
            RTC_SYNC_SendMode(system_mode);

            previous_mode = system_mode;
            EVENT_SYNC_ResetAll();
        }


        /*
         * 3. 감시모드가 아닌 경우
         */

        if (system_mode != SYSTEM_MODE_MONITORING)
        {
            MOTOR_Stop();
            RGB_LED_SetColor(RGB_OFF);
            BUZZER_Stop();

            RTC_SYNC_Task();

           _delay_ms(US_SAMPLE_INTERVAL_MS);

            if (schedule_check_elapsed_ms < 1000)
            {
                schedule_check_elapsed_ms += US_SAMPLE_INTERVAL_MS;

                if (schedule_check_elapsed_ms > 1000)
                    schedule_check_elapsed_ms = 1000;
            }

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
        /* 온도 위험 상태에서만 팬 구동 */
        if (temperature_status == TEMP_DANGER)
        {
            MOTOR_Start();
        }
        else
        {
            MOTOR_Stop();
        }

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

        /* 앱 알림 및 진동 이벤트 송신 */
        EVENT_SYNC_Update(
            occupancy_state,
            temperature_status,
            collision_status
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

        /* 앱 상태 카드 갱신 */
        STATUS_SYNC_Send(
            system_mode,
            occupancy_state,
            temperature_tenths_c,
            temperature_status,
            collision_status
        );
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

        if (schedule_check_elapsed_ms < 1000)
        {
            schedule_check_elapsed_ms += US_SAMPLE_INTERVAL_MS;

            if (schedule_check_elapsed_ms > 1000)
                schedule_check_elapsed_ms = 1000;
        }
    }
}