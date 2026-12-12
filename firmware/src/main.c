#include "common.h"
#include "drivers.h"
#include "logic/occupancy.h"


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

    OccupancyFilterStatus occupancy_status;

    LCD_Init();

    US_Init();
    PIR_Init();

    Occupancy_Init();

    PCMON_Init();

    LCD_Clear();

    while (1)
    {
        /* 센서 측정 */
        us_status = US_ReadDistance(&distance_tenths);

        pir_state = PIR_Read();

        /* 초음파 점유 판정 */
        occupancy_status =
            Occupancy_Update(us_status, distance_tenths);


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


        /* 두 번째 줄: 점유 감지 상태 */
        LCD_Pos(1, 0);

        switch (occupancy_status)
        {
            case OCC_FILTER_CLEAR:

                LCD_PrintText("OCC: CLEAR      ");

                break;


            case OCC_FILTER_CANDIDATE:

                LCD_PrintText("OCC: CHECK ");

                LCD_PrintNumber(
                    Occupancy_GetElapsedTime()
                );

                LCD_PrintText("ms  ");

                break;


            case OCC_FILTER_CONFIRMED:

                LCD_PrintText("OCC: DETECTED   ");

                break;


            default:

                LCD_PrintText("OCC: ERROR      ");

                break;
        }


        /* PC 모니터 */
        PCMON_Update(
            us_status,
            distance_tenths,
            pir_state
        );

        _delay_ms(US_SAMPLE_INTERVAL_MS);
    }
}