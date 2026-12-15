#include "rtc_sync.h"

#include "communication/hc06.h"
#include "drivers/rtc/ds1307.h"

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


/* 명령 처리 */
static void RTC_SYNC_ProcessCommand(char *command)
{
    RTC_Time time;

    /* 스마트폰 시간 동기화 */
    if (strncmp(command, "T ", 2) == 0)
    {
        char *value = command + 2;

        /* 시간 문자열 검사 */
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

        /* 시간 범위 검사 */
        if (time.hour > 23 ||
            time.minute > 59 ||
            time.second > 59)
        {
            HC06_SendString("$ER,T_RANGE\n");
            return;
        }

        /* RTC 기록 */
        if (!DS1307_SetTime(&time))
        {
            HC06_SendString("$ER,T_WRITE\n");
            return;
        }

        /*
         * 앱은 $OK,T 수신 후
         * 자동으로 G 명령을 전송한다.
         */
        HC06_SendString("$OK,T\n");

        return;
    }


    /* RTC 시간 조회 */
    if (strcmp(command, "G") == 0)
    {
        RTC_SYNC_SendTime();
        return;
    }

    /*
     * Q, R, W, AS, AT, AC는
     * 현재 RTC 동기화 단계에서는 처리하지 않는다.
     */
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
            /* 명령 길이 초과 */
            command_index = 0;
        }
    }
}
