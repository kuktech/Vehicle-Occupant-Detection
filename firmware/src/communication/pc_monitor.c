
#include "pc_monitor.h"

/* Bluetooth 로그 출력 영역 */
#define PCMON_LOG_TOP       24
#define PCMON_LOG_BOTTOM    40

static uint8_t log_row = PCMON_LOG_TOP;


#define PCMON_BAUD  115200UL
#define PCMON_UBRR  ((F_CPU / (16UL * PCMON_BAUD)) - 1UL)

/* UART1 문자 송신 */
static void PCMON_SendChar(char data)
{
    while (!(UCSR1A & (1 << UDRE1)));

    UDR1 = data;
}

/* UART1 문자열 송신 */
static void PCMON_SendString(const char *str)
{
    while (*str)
    {
        PCMON_SendChar(*str++);
    }
}

/* 정수 출력 */
static void PCMON_SendNumber(uint16_t value)
{
    char digits[5];
    uint8_t count = 0;

    do
    {
        digits[count++] = '0' + (value % 10);
        value /= 10;
    }
    while (value > 0 && count < 5);

    while (count > 0)
    {
        PCMON_SendChar(digits[--count]);
    }
}

/* ANSI 커서 위치 지정 */
static void PCMON_SetCursor(uint8_t row, uint8_t col)
{
    PCMON_SendString("\x1B[");

    PCMON_SendNumber(row);
    PCMON_SendChar(';');
    PCMON_SendNumber(col);

    PCMON_SendChar('H');
}

/* 지정 위치에 고정 폭 문자열 출력 */
static void PCMON_WriteAt(uint8_t row,
                          uint8_t col,
                          const char *str,
                          uint8_t width)
{
    uint8_t count = 0;

    PCMON_SetCursor(row, col);

    while (*str && count < width)
    {
        PCMON_SendChar(*str++);
        count++;
    }

    /* 이전 출력의 잔여 문자 제거 */
    while (count < width)
    {
        PCMON_SendChar(' ');
        count++;
    }
}

/* 초기 화면 구성 */
static void PCMON_DrawScreen(void)
{
    PCMON_SendString("\x1B[2J");
    PCMON_SendString("\x1B[H");

    PCMON_WriteAt(1, 1, "VEHICLE OCCUPANT MONITOR", 30);
    PCMON_WriteAt(2, 1, "------------------------------", 30);

    PCMON_WriteAt(4, 1, "[ SYSTEM STATUS :", 20); 
    PCMON_WriteAt(5, 1, "IGNITION STATUS :", 20);
    PCMON_WriteAt(6, 1, "DOOR STATUS :", 20);
   

    PCMON_WriteAt(8, 1, "[ SENSOR INFORMATION ]", 30);
    PCMON_WriteAt(9, 1, "Seat STATUS :", 15);
    PCMON_WriteAt(10, 1, "ULTRASONIC :", 15);
    PCMON_WriteAt(11, 1, "PIR        :", 15);

    PCMON_WriteAt(13, 1, "[ TEMPERATURE INFORMATION ]", 30);
    PCMON_WriteAt(14, 1, "TEMP STATUS :", 15);
    PCMON_WriteAt(15, 1, "TEMP :", 15);
  
    PCMON_WriteAt(17, 1, "[ COLLISION INFORMATION ]", 30);
    PCMON_WriteAt(18, 1, "COLLISION STATUS :", 20);
    PCMON_WriteAt(19, 1, "COLLISION SENSOR :", 20);


    PCMON_WriteAt(21, 1, "------------------------------", 30);
    PCMON_WriteAt(22, 1, "FUTURE MODULES : RESERVED", 30);
}

/* USART1 초기화 */
void PCMON_Init(void)
{
    /* PD2 = RXD1 입력 */
    DDRD &= ~(1 << PD2);

    /* PD3 = TXD1 출력 */
    DDRD |= (1 << PD3);

    /* Baud Rate 설정 */
    UBRR1H = (uint8_t)(PCMON_UBRR >> 8);
    UBRR1L = (uint8_t)PCMON_UBRR;

    /* USART1 비동기, 8 data bits, 1 stop bit, no parity */
    UCSR1A = 0;

    UCSR1C = (1 << UCSZ11) | (1 << UCSZ10);

    /* 송신 활성화 */
    UCSR1B = (1 << TXEN1);

    /* 화면 최초 1회 구성 */
    PCMON_DrawScreen();

    /* Bluetooth 로그 영역 초기화 */
    PCMON_SendString("\x1B[24;40r");
    PCMON_SetCursor(24, 1);

    log_row = PCMON_LOG_TOP;
}


/* 센서 데이터 갱신 */
void PCMON_Update(OccupancyState occupancy_state,
                  US_Status us_status,
                  uint16_t distance_tenths_cm,
                  uint8_t pir_state,
                  uint16_t temperature_tenths_c,
                  TemperatureState temperature_status,
                  CollisionState collision_status
                )
{
    /* 센서 융합 최종 판정 */
    switch (occupancy_state)
    {
        case OCCUPANCY_OBJECT:
            PCMON_WriteAt(9, 17, "OBJECT", 18);
            break;

        case OCCUPANCY_OCCUPANT:
            PCMON_WriteAt(9, 17, "OCCUPANT", 18);
            break;

        case OCCUPANCY_NORMAL:
            PCMON_WriteAt(9, 17, "NORMAL", 18);
            break;

        case OCCUPANCY_CHECK:
            PCMON_WriteAt(9, 17, "CHECK", 18);
            break;

        default:
            PCMON_WriteAt(9, 17, "UNKNOWN", 18);
            break;
    }

    /* 초음파 센서 */
    switch (us_status)
    {
        case US_OK:
            PCMON_SetCursor(10, 15);

            PCMON_SendNumber(distance_tenths_cm / 10);
            PCMON_SendChar('.');
            PCMON_SendChar('0' + (distance_tenths_cm % 10));

            PCMON_SendString(" cm");
            PCMON_SendString("       ");
            break;

        case US_NO_ECHO:
            PCMON_WriteAt(10, 15, "NO ECHO", 18);
            break;

        case US_ECHO_STUCK:
            PCMON_WriteAt(10, 15, "ECHO STUCK", 18);
            break;

        default:
            PCMON_WriteAt(10, 15, "UNKNOWN", 18);
            break;
    }

    /* PIR 센서 */
    if (pir_state)
    {
        PCMON_WriteAt(11, 15, "DETECTED", 18);
    }
    else
    {
        PCMON_WriteAt(11, 15, "NOT DETECTED", 18);
    }

    /* 온도센서 */
    PCMON_SetCursor(15, 15);

    PCMON_SendNumber(temperature_tenths_c / 10);

    PCMON_SendChar('.');

    PCMON_SendChar(
        '0' + (temperature_tenths_c % 10)
    );
    PCMON_SendString(" C");

    switch (temperature_status)
    {
    case TEMP_NORMAL:
        PCMON_WriteAt(14, 15, "NORMAL", 18);
        break;

    case TEMP_WARNING:
        PCMON_WriteAt(14, 15, "FIRE WARNING", 18);
        break;

    case TEMP_DANGER:
        PCMON_WriteAt(14, 15, "FIRE DANGER", 18);
        break;

    default:
        PCMON_WriteAt(14, 15, "UNKNOWN", 18);
        break;
    }

    /* 충돌센서 원시 감지 상태 */
    if (collision_status == COLLISION_DETECTED)
    {
        PCMON_WriteAt(19, 20, "DETECTED", 18);
    }
    else
    {
        PCMON_WriteAt(19, 20, "NOT DETECTED", 18);
    }


    /* 충돌 최종 상태 */
    switch (collision_status)
    {
        case COLLISION_NORMAL:

            PCMON_WriteAt(18, 20, "NORMAL", 18);

            break;

        case COLLISION_DETECTED:

            PCMON_WriteAt(18, 20, "COLLISION DETECTED", 18);

            break;

        default:

            PCMON_WriteAt(18, 20, "UNKNOWN", 18);

            break;
    }
}

/* 시스템 모드 및 시동 상태 갱신 */
void PCMON_UpdateSystemStatus(
    SystemMode system_mode,
    IgnitionState ignition_state,
    uint8_t door_closed
)
{
    /* 시스템 모드 */
    switch (system_mode)
    {
        case SYSTEM_MODE_DRIVING:
            PCMON_WriteAt(4, 19, "DRIVING MODE ]", 20);
            break;

        case SYSTEM_MODE_STANDBY:
            PCMON_WriteAt(4, 19, "STANDBY MODE ]", 20);
            break;

        case SYSTEM_MODE_MONITORING:
            PCMON_WriteAt(4, 19, "MONITOR MODE ]", 20);
            break;

        default:
            PCMON_WriteAt(4, 19, "UNKNOWN MODE ]", 20);
            break;
    }

    /* 시동 상태 */
    switch (ignition_state)
    {
        case IGNITION_ON:
            PCMON_WriteAt(5, 20, "ON", 18);
            break;

        case IGNITION_OFF:
            PCMON_WriteAt(5, 20, "OFF", 18);
            break;

        default:
            PCMON_WriteAt(5, 20, "UNKNOWN", 18);
            break;
    }

    /* 차량 문 상태 */
    if (door_closed)
    {
        PCMON_WriteAt(6, 20, "CLOSED", 18);
    }
    else
    {
        PCMON_WriteAt(6, 20, "OPEN", 18);
    }
}



/* Bluetooth 로그 출력 공통 함수 */
static void PCMON_LogBluetooth(const char *direction,
                               const char *data)
{
    /* 로그 출력 위치 지정 */
    PCMON_SetCursor(log_row, 1);

    /* 송수신 방향 표시 */
    PCMON_SendString(direction);

    /* 데이터 출력 */
    while (*data)
    {
        /* CR은 무시 */
        if (*data == '\r')
        {
            data++;
            continue;
        }

        /* LF는 로그 한 줄의 종료 */
        if (*data == '\n')
            break;

        PCMON_SendChar(*data++);
    }

    /* 줄바꿈 */
    PCMON_SendString("\r\n");

    /* 로그 영역 순환 */
    if (log_row < PCMON_LOG_BOTTOM)
    {
        log_row++;
    }
    else
    {
        /* 로그 영역만 스크롤 */
        PCMON_SendString("\x1B[24;40r");

        log_row = PCMON_LOG_BOTTOM;
    }
}


/* HC-06 수신 로그 */
void PCMON_LogBluetoothRx(const char *data)
{
    PCMON_LogBluetooth("[RX] ", data);
}


/* HC-06 송신 로그 */
void PCMON_LogBluetoothTx(const char *data)
{
    PCMON_LogBluetooth("[TX] ", data);
}