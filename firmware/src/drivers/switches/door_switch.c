#include "door_switch.h"

/* 차량 문 스위치 초기화 */
void DOOR_Init(void)
{
    /* PE5 입력 설정 */
    DOOR_DDR &= ~(1 << DOOR_PIN);

    /* 내부 Pull-up 활성화 */
    DOOR_PORT |= (1 << DOOR_PIN);
}

/* 차량 문 닫힘 상태 반환 */
uint8_t DOOR_ReadClosed(void)
{
    uint8_t input_level;

    input_level = (PINE & (1 << DOOR_PIN)) ? 1 : 0;

    if (input_level == DOOR_CLOSED_ACTIVE_LEVEL)
    {
        return 1;   // 문 닫힘
    }

    return 0;       // 문 열림
}