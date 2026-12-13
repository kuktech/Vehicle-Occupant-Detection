#include "rgb_led.h"

/* RGB LED 전체 핀 마스크 */
#define RGB_LED_MASK ((1 << RGB_LED_R_PIN) | \
                      (1 << RGB_LED_G_PIN) | \
                      (1 << RGB_LED_B_PIN))

/* LED 출력 */
static void RGB_LED_Write(uint8_t red,
                          uint8_t green,
                          uint8_t blue)
{
#if RGB_LED_ACTIVE_LEVEL == RGB_LED_ACTIVE_HIGH

    RGB_LED_PORT &= ~RGB_LED_MASK;

    if (red)
        RGB_LED_PORT |= (1 << RGB_LED_R_PIN);

    if (green)
        RGB_LED_PORT |= (1 << RGB_LED_G_PIN);

    if (blue)
        RGB_LED_PORT |= (1 << RGB_LED_B_PIN);

#else

    RGB_LED_PORT |= RGB_LED_MASK;

    if (red)
        RGB_LED_PORT &= ~(1 << RGB_LED_R_PIN);

    if (green)
        RGB_LED_PORT &= ~(1 << RGB_LED_G_PIN);

    if (blue)
        RGB_LED_PORT &= ~(1 << RGB_LED_B_PIN);

#endif
}

/* 초기화 */
void RGB_LED_Init(void)
{
    RGB_LED_DDR |= RGB_LED_MASK;

    RGB_LED_SetColor(RGB_OFF);
}

/* 색상 출력 */
void RGB_LED_SetColor(RGB_LED_Color color)
{
    switch (color)
    {
        case RGB_RED:
            RGB_LED_Write(1, 0, 0);
            break;

        case RGB_GREEN:
            RGB_LED_Write(0, 1, 0);
            break;

        case RGB_BLUE:
            RGB_LED_Write(0, 0, 1);
            break;

        case RGB_YELLOW:
            RGB_LED_Write(1, 1, 0);
            break;

        case RGB_OFF:
        default:
            RGB_LED_Write(0, 0, 0);
            break;
    }
}