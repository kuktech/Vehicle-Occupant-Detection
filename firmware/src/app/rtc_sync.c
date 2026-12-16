#include "rtc_sync.h"

#include "communication/hc06.h"
#include "drivers/rtc/ds1307.h"
#include "logic/system_status.h"
#include "communication/pc_monitor.h"
#include "logic/occupancy.h"
#include "status_sync.h"
#include "schedule_sync.h"

#define COMMAND_BUFFER_SIZE 24

static char command_buffer[COMMAND_BUFFER_SIZE];

static uint8_t command_index = 0;
/* 뒷좌석 확인 명령 수신 플래그 */
static uint8_t seat_ack_pending = 0;
/* 충돌 확인 명령 수신 플래그 */
static uint8_t collision_ack_pending = 0;

/* HC-06 송신 및 PC 모니터 로그 */
static void RTC_SYNC_SendBluetooth(const char *data)
{
    PCMON_LogBluetoothTx(data);

    HC06_SendString(data);
}

/* 숫자 문자열 검사 */
static uint8_t IsDigitString(const char *str)
{
    while (*str)
    {
        if (*str < '0' || *str > '9')
            return 0;

        str++;
    }

    return 1;
}


/* RTC 시간 앱으로 전송 */
static void RTC_SYNC_SendTime(void)
{
    RTC_Time time;
    char response[24];

    if (!DS1307_GetTime(&time))
    {
        RTC_SYNC_SendBluetooth("$ER,RTC_READ\n");
        return;
    }

    snprintf(
        response,
        sizeof(response),
        "$TM,%02u,%02u,%02u\n",
        time.hour,
        time.minute,
        time.second
    );

    RTC_SYNC_SendBluetooth(response);
}


/* 시스템 모드 앱으로 전송 */
void RTC_SYNC_SendMode(SystemMode mode)
{
    char response[16];
    char mode_char;

    switch (mode)
    {
        case SYSTEM_MODE_DRIVING:
            mode_char = 'I';
            break;

        case SYSTEM_MODE_STANDBY:
            mode_char = 'S';
            break;

        case SYSTEM_MODE_MONITORING:
            mode_char = 'M';
            break;

        default:
            return;
    }

    snprintf(
        response,
        sizeof(response),
        "$MD,%c\n",
        mode_char
    );

    RTC_SYNC_SendBluetooth(response);
}


/* 명령 처리 */
static void RTC_SYNC_ProcessCommand(char *command)
{
    RTC_Time time;

    /* 초기 모드 요청 */
    if (strcmp(command, "Q") == 0)
    {
        RTC_SYNC_SendMode(SYSTEM_STATUS_GetMode());
        return;
    }

    /* 스마트폰 시간 동기화 */
    if (strncmp(command, "T ", 2) == 0)
    {
        char *value = command + 2;

        if (strlen(value) != 6 ||
            !IsDigitString(value))
        {
            RTC_SYNC_SendBluetooth("$ER,T_FORMAT\n");
            return;
        }

        time.hour =
            (value[0] - '0') * 10 +
            (value[1] - '0');

        time.minute =
            (value[2] - '0') * 10 +
            (value[3] - '0');

        time.second =
            (value[4] - '0') * 10 +
            (value[5] - '0');

        if (time.hour > 23 ||
            time.minute > 59 ||
            time.second > 59)
        {
            RTC_SYNC_SendBluetooth("$ER,T_RANGE\n");
            return;
        }

        if (!DS1307_SetTime(&time))
        {
            RTC_SYNC_SendBluetooth("$ER,T_WRITE\n");
            return;
        }

        RTC_SYNC_SendBluetooth("$OK,T\n");

        return;
    }
        /* 감시 예약 설정 저장 */
    if (strncmp(command, "W ", 2) == 0)
    {
        ScheduleConfig config;

        unsigned int enabled;
        unsigned int start_time;
        unsigned int end_time;

        char extra;

        if (sscanf(
                command,
                "W %u %u %u %c",
                &enabled,
                &start_time,
                &end_time,
                &extra
            ) != 3)
        {
            RTC_SYNC_SendBluetooth("$ER,W_FORMAT\n");
            return;
        }

        if (enabled > 1)
        {
            RTC_SYNC_SendBluetooth("$ER,W_RANGE\n");
            return;
        }

        if (start_time > 2359 ||
            end_time > 2359 ||
            start_time % 100 > 59 ||
            end_time % 100 > 59)
        {
            RTC_SYNC_SendBluetooth("$ER,W_RANGE\n");
            return;
        }

        config.enabled = (uint8_t)enabled;

        config.start_hour = start_time / 100;
        config.start_minute = start_time % 100;

        config.end_hour = end_time / 100;
        config.end_minute = end_time % 100;

        if (!SCHEDULE_SYNC_Save(&config))
        {
            RTC_SYNC_SendBluetooth("$ER,W_WRITE\n");
            return;
        }

        RTC_SYNC_SendBluetooth("$OK,W\n");

        return;
    }
    /* RTC 시간 조회 (앱이 1초마다 폴링) */
    if (strcmp(command, "G") == 0)
    {
        RTC_SYNC_SendTime();

        /*
         * 모드도 매 폴링마다 함께 전송한다.
         * 모드 전환 시 1회 송신(push)이 유실되거나 오염돼도
         * 최대 1초 안에 앱이 현재 모드로 자동 복구된다.
         */
        RTC_SYNC_SendMode(SYSTEM_STATUS_GetMode());
        return;
    }

    /* 뒷좌석 감지 상태 확인 및 초기화 */
    if (strcmp(command, "AS") == 0)
    {
        if (SYSTEM_STATUS_GetMode() == SYSTEM_MODE_MONITORING)
        {
            Occupancy_ResetDetection();
            seat_ack_pending = 1;
        }

        return;
    }
    /* 충돌 감지 상태 확인 및 초기화 */
    if (strcmp(command, "AC") == 0)
    {
        if (SYSTEM_STATUS_GetMode() == SYSTEM_MODE_MONITORING)
        {
            collision_ack_pending = 1;
        }

        return;
    }
}
    
/* 초기화 */
void RTC_SYNC_Init(void)
{
    command_index = 0;

    memset(command_buffer, 0, sizeof(command_buffer));
}


/* 메인 루프에서 반복 호출 */
void RTC_SYNC_Task(void)
{
    char data;

    while (HC06_ReadByte(&data))
    {
        /* CR 무시 */
        if (data == '\r')
            continue;

        /* LF: 명령 종료 */
        if (data == '\n')
        {
            command_buffer[command_index] = '\0';

            if (command_index > 0)
{
                /* HC-06 수신 명령 로그 */
                PCMON_LogBluetoothRx(command_buffer);

                RTC_SYNC_ProcessCommand(command_buffer);
            }

            command_index = 0;

            continue;
        }

        /* 버퍼 범위 검사 */
        if (command_index < COMMAND_BUFFER_SIZE - 1)
        {
            command_buffer[command_index++] = data;
        }
        else
        {
            command_index = 0;
        }
    }
}

/* 뒷좌석 확인 명령 처리 여부 반환 */
uint8_t RTC_SYNC_ConsumeSeatAck(void)
{
    if (seat_ack_pending)
    {
        seat_ack_pending = 0;
        return 1;
    }

    return 0;
}

/* 충돌 확인 명령 처리 여부 반환 */
uint8_t RTC_SYNC_ConsumeCollisionAck(void)
{
    if (collision_ack_pending)
    {
        collision_ack_pending = 0;
        return 1;
    }

    return 0;
}