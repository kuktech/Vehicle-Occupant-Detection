#include "rtc_sync.h"

#include "communication/hc06.h"
#include "drivers/rtc/ds1307.h"
#include "logic/system_status.h"

#define COMMAND_BUFFER_SIZE 24

static char command_buffer[COMMAND_BUFFER_SIZE];

static uint8_t command_index = 0;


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
        HC06_SendString("$ER,RTC_READ\n");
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

    HC06_SendString(response);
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

    HC06_SendString(response);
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
            HC06_SendString("$ER,T_FORMAT\n");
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
            HC06_SendString("$ER,T_RANGE\n");
            return;
        }

        if (!DS1307_SetTime(&time))
        {
            HC06_SendString("$ER,T_WRITE\n");
            return;
        }

        HC06_SendString("$OK,T\n");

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
