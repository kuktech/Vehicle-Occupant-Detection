#include "ds1307.h"

#define DS1307_ADDRESS 0x68
#define TWI_TIMEOUT    60000UL


/* DEC → BCD */
static uint8_t DEC_To_BCD(uint8_t value)
{
    return ((value / 10) << 4) | (value % 10);
}


/* BCD 유효성 검사 */
static uint8_t BCD_IsValid(uint8_t value)
{
    return (((value & 0x0F) <= 9) &&
            (((value >> 4) & 0x0F) <= 9));
}


/* BCD → DEC */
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
            return 0;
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
        return 0;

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


/* TWI 데이터 전송
 * expected_status:
 * 0x18 = SLA+W ACK
 * 0x28 = DATA ACK
 * 0x40 = SLA+R ACK
 */
static uint8_t TWI_Write(uint8_t data,
                         uint8_t expected_status)
{
    TWDR = data;

    TWCR =
        (1 << TWINT) |
        (1 << TWEN);

    if (!TWI_Wait())
        return 0;

    return ((TWSR & 0xF8) == expected_status);
}


/* TWI 데이터 수신 */
static uint8_t TWI_Read(uint8_t ack, uint8_t *data)
{
    TWCR =
        (1 << TWINT) |
        (1 << TWEN) |
        (ack ? (1 << TWEA) : 0);

    if (!TWI_Wait())
        return 0;

    uint8_t status = TWSR & 0xF8;

    if (ack && status != 0x50)
        return 0;

    if (!ack && status != 0x58)
        return 0;

    *data = TWDR;

    return 1;
}


/* TWI 초기화 */
void DS1307_Init(void)
{
    TWSR = 0x00;

    /* 약 100kHz */
    TWBR = 66;

    TWCR = (1 << TWEN);
}


/* RTC 시간 기록 */
uint8_t DS1307_SetTime(RTC_Time *time)
{
    if (time == 0)
        return 0;

    if (time->hour > 23 ||
        time->minute > 59 ||
        time->second > 59)
    {
        return 0;
    }

    /* START */
    if (!TWI_Start())
        goto error;

    /* SLA+W */
    if (!TWI_Write(DS1307_ADDRESS << 1, 0x18))
        goto error;

    /* Seconds Register */
    if (!TWI_Write(0x00, 0x28))
        goto error;

    /* Seconds */
    if (!TWI_Write(DEC_To_BCD(time->second), 0x28))
        goto error;

    /* Minutes */
    if (!TWI_Write(DEC_To_BCD(time->minute), 0x28))
        goto error;

    /* Hours: 24-hour mode */
    if (!TWI_Write(DEC_To_BCD(time->hour), 0x28))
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

    if (time == 0)
        return 0;

    /* START */
    if (!TWI_Start())
        goto error;

    /* SLA+W */
    if (!TWI_Write(DS1307_ADDRESS << 1, 0x18))
        goto error;

    /* Register Address */
    if (!TWI_Write(0x00, 0x28))
        goto error;

    /* Repeated START */
    if (!TWI_Start())
        goto error;

    /* SLA+R */
    if (!TWI_Write((DS1307_ADDRESS << 1) | 1, 0x40))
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

    /* CH bit 검사 */
    if (sec & 0x80)
        return 0;

    sec &= 0x7F;
    min &= 0x7F;

    /* BCD 유효성 검사 */
    if (!BCD_IsValid(sec) || !BCD_IsValid(min))
        return 0;

    time->second = BCD_To_DEC(sec);
    time->minute = BCD_To_DEC(min);

    /* 12-hour mode */
    if (hour & 0x40)
    {
        uint8_t h = hour & 0x1F;

        if (!BCD_IsValid(h))
            return 0;

        h = BCD_To_DEC(h);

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
        uint8_t h = hour & 0x3F;

        if (!BCD_IsValid(h))
            return 0;

        time->hour = BCD_To_DEC(h);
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
