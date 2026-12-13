#include "collision.h"

/* 충돌 이벤트 플래그 */
static volatile uint8_t collision_event = 0;

/* INT7 외부 인터럽트 */
ISR(INT7_vect)
{
    collision_event = 1;
}

/* 충돌센서 초기화 */
void COLLISION_Init(void)
{
    /* PE7 입력 설정 */
    COLLISION_DDR &= ~(1 << COLLISION_PIN);

    /* 내부 Pull-up 비활성화 */
    COLLISION_PORT &= ~(1 << COLLISION_PIN);

    /* 이전 인터럽트 플래그 제거 */
    EIFR = (1 << INTF7);

#if COLLISION_ACTIVE_LEVEL == COLLISION_ACTIVE_LOW

    /* INT7 하강 에지 감지 */
    EICRB &= ~(1 << ISC70);
    EICRB |=  (1 << ISC71);

#elif COLLISION_ACTIVE_LEVEL == COLLISION_ACTIVE_HIGH

    /* INT7 상승 에지 감지 */
    EICRB |= (1 << ISC71);
    EICRB |= (1 << ISC70);

#endif

    /* 인터럽트 이벤트 초기화 */
    collision_event = 0;

    /* 초기에는 INT7 비활성화 */
    EIMSK &= ~(1 << INT7);
}


/* 인터럽트 이벤트 읽기 */
uint8_t COLLISION_GetEvent(void)
{
    uint8_t event;

    /* ISR과 공유하는 변수의 읽기/초기화를 원자적으로 처리 */
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        event = collision_event;
        collision_event = 0;
    }

    return event;
}

/* 충돌센서 인터럽트 활성화 */
void COLLISION_Enable(void)
{
    EIFR = (1 << INTF7);
    EIMSK |= (1 << INT7);
}


/* 충돌센서 인터럽트 비활성화 */
void COLLISION_Disable(void)
{
    EIMSK &= ~(1 << INT7);
}


/* 충돌 이벤트 초기화 */
void COLLISION_ClearEvent(void)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        collision_event = 0;
    }

    EIFR = (1 << INTF7);
}