#include "pir.h"

void PIR_Init(void)
{
    // PE6 입력 설정
    PIR_DDR &= ~(1 << PIR_PIN);

    // 내부 Pull-up 비활성화
    PIR_PORT &= ~(1 << PIR_PIN);
}

uint8_t PIR_Read(void)
{
    return (PINE & (1 << PIR_PIN)) ? 1 : 0;
}
