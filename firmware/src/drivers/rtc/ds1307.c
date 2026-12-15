#include "ds1307.h"

/* DS1307 주소 */
#define DS1307_ADDRESS 0x68

/* TWI 제한 대기 횟수 */
#define TWI_TIMEOUT 60000UL


/* BCD 변환 */
static uint8_t DEC_To_BCD(uint8_t value)
{
    return ((value / 10) << 4) | (value % 10);
}


static uint8_t BCD_To_DEC(uint8_t value)
{
    return ((value >> 4) * 10) + (value & 0x0F);
}


/* TWI 완료 대기 */
static uint8_t TWI_Wait(void)
{
    uint32_t timeout = TWI_TIMEOUT;

    while (!(TWCR & (1 << TWINT)))
    {
        if (--timeout == 0)
        {
            return 0;
        }
    }

    return 1;
}


/* TWI START */
static uint8_t TWI_Start(void)
{
    TWCR =
        (1 << TWINT) |
        (1 << TWSTA) |
        (1 << TWEN);

    if (!TWI_Wait())
    {
        return 0;
    }

    uint8_t status = TWSR & 0xF8;

    return (status == 0x08 || status == 0x10);
}


/* TWI STOP */
static void TWI_Stop(void)
{
    TWCR =
        (1 << TWINT) |
        (1 << TWSTO) |
        (1 << TWEN);
}


/* TWI 데이터 송신 */
static uint8_t TWI_Write(uint8_t data)
{
    TWDR = data;

    TWCR =
        (1 << TWINT) |
        (1 << TWEN);

    if (!TWI_Wait())
    {
        return 0;
    }

    return ((TWSR & 0xF8) == 0x28);
}


/* TWI 데이터 수신 */
static uint8_t TWI_Read(uint8_t ack, uint8_t *data)
{
    TWCR =
        (1 << TWINT) |
        (1 << TWEN) |
        (ack ? (1 << TWEA) : 0);

    if (!TWI_Wait())
    {
        return 0;
    }

    uint8_t status = TWSR & 0xF8;

    if (ack && status != 0x50)
    {
        return 0;
    }

    if (!ack && status != 0x58)
    {
        return 0;
    }

    *data = TWDR;

    return 1;
}


/* TWI 초기화 */
void DS1307_Init(void)
{
    /* Prescaler = 1 */
    TWSR = 0x00;

    /* 약 100kHz */
    TWBR = 66;

    /* TWI 활성화 */
    TWCR = (1 << TWEN);
}


/* RTC 시간 기록 */
uint8_t DS1307_SetTime(RTC_Time *time)
{
    if (time->hour > 23 ||
        time->minute > 59 ||
        time->second > 59)
    {
        return 0;
    }

    if (!TWI_Start())
        goto error;

    if (!TWI_Write(DS1307_ADDRESS << 1))
        goto error;

    /* Seconds Register */
    if (!TWI_Write(0x00))
        goto error;

    /* CH 비트 = 0으로 기록하여 발진 활성화 */
    if (!TWI_Write(DEC_To_BCD(time->second)))
        goto error;

    /* Minutes Register */
    if (!TWI_Write(DEC_To_BCD(time->minute)))
        goto error;

    /* Hours Register - 24시간 모드 */
    if (!TWI_Write(DEC_To_BCD(time->hour)))
        goto error;

    TWI_Stop();

    return 1;

error:

    TWI_Stop();

    return 0;
}


/* RTC 시간 읽기 */
uint8_t DS1307_GetTime(RTC_Time *time)
{
    uint8_t sec;
    uint8_t min;
    uint8_t hour;

    /* 읽을 레지스터 지정 */
    if (!TWI_Start())
        goto error;

    if (!TWI_Write(DS1307_ADDRESS << 1))
        goto error;

    if (!TWI_Write(0x00))
        goto error;

    /* Repeated START */
    if (!TWI_Start())
        goto error;

    if (!TWI_Write((DS1307_ADDRESS << 1) | 1))
        goto error;

    /* Seconds */
    if (!TWI_Read(1, &sec))
        goto error;

    /* Minutes */
    if (!TWI_Read(1, &min))
        goto error;

    /* Hours */
    if (!TWI_Read(0, &hour))
        goto error;

    TWI_Stop();

    /* CH 비트 검사 */
    if (sec & 0x80)
    {
        return 0;
    }

    /* 초, 분 변환 */
    time->second = BCD_To_DEC(sec & 0x7F);
    time->minute = BCD_To_DEC(min & 0x7F);

    /* 시간 변환 */
    if (hour & 0x40)
    {
        /* 12시간 모드 */
        uint8_t h = BCD_To_DEC(hour & 0x1F);

        if (h < 1 || h > 12)
            return 0;

        if (hour & 0x20)
        {
            time->hour = (h == 12) ? 12 : h + 12;
        }
        else
        {
            time->hour = (h == 12) ? 0 : h;
        }
    }
    else
    {
        /* 24시간 모드 */
        time->hour = BCD_To_DEC(hour & 0x3F);
    }

    if (time->second > 59 ||
        time->minute > 59 ||
        time->hour > 23)
    {
        return 0;
    }

    return 1;

error:

    TWI_Stop();

    return 0;
}