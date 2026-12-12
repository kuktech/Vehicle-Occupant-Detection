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

    LCD_Init();

    US_Init();
    PIR_Init();

    PCMON_Init();

    LCD_Clear();

    while (1)
    {
        // 센서 데이터 읽기
        us_status = US_ReadDistance(&distance_tenths);
        pir_state = PIR_Read();

        // 첫 번째 줄: 초음파 거리
        LCD_Pos(0, 0);

        if (us_status == US_OK)
        {
            LCD_PrintText("US: ");

            // 정수 부분
            LCD_PrintNumber(distance_tenths / 10);

            LCD_CHAR('.');

            // 소수점 첫째 자리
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

        // 두 번째 줄: PIR 상태
        LCD_Pos(1, 0);

        if (pir_state)
        {
            LCD_PrintText("PIR: DETECTED   ");
        }
        else
        {
            LCD_PrintText("PIR: CLEAR      ");
        }

        PCMON_Update(us_status, distance_tenths, pir_state);

        _delay_ms(200);
    }
}

