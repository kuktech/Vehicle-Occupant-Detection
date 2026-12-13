#ifndef RGB_LED_H
#define RGB_LED_H

#include "common.h"

typedef enum
{
    RGB_OFF = 0,
    RGB_RED,
    RGB_GREEN,
    RGB_BLUE,
    RGB_YELLOW
} RGB_LED_Color;

/* RGB LED 초기화 */
void RGB_LED_Init(void);

/* RGB LED 색상 출력 */
void RGB_LED_SetColor(RGB_LED_Color color);

#endif