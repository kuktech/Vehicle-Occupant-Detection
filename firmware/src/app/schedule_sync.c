#include "schedule_sync.h"

#include "drivers/storage/eeprom.h"

#define SCHEDULE_EEPROM_ADDRESS  0x0000
#define SCHEDULE_MAGIC           0xA5

typedef struct
{
    uint8_t magic;

    uint8_t enabled;

    uint8_t start_hour;
    uint8_t start_minute;

    uint8_t end_hour;
    uint8_t end_minute;

} ScheduleStorage;

static ScheduleConfig current_schedule;

static uint8_t SCHEDULE_SYNC_IsValid(
    const ScheduleConfig *config
)
{
    if (config->enabled > 1)
        return 0;

    if (config->start_hour > 23 ||
        config->end_hour > 23)
        return 0;

    if (config->start_minute > 59 ||
        config->end_minute > 59)
        return 0;

    return 1;
}


uint8_t SCHEDULE_SYNC_Load(
    ScheduleConfig *config
)
{
    ScheduleStorage storage;

    EEPROM_ReadBlock(
        SCHEDULE_EEPROM_ADDRESS,
        &storage,
        sizeof(storage)
    );

    if (storage.magic != SCHEDULE_MAGIC)
        return 0;

    config->enabled = storage.enabled;

    config->start_hour = storage.start_hour;
    config->start_minute = storage.start_minute;

    config->end_hour = storage.end_hour;
    config->end_minute = storage.end_minute;

    if (!SCHEDULE_SYNC_IsValid(config))
        return 0;

    return 1;
}


uint8_t SCHEDULE_SYNC_Save(
    const ScheduleConfig *config
)
{
    ScheduleStorage storage;

    if (!SCHEDULE_SYNC_IsValid(config))
        return 0;

    storage.magic = SCHEDULE_MAGIC;

    storage.enabled = config->enabled;

    storage.start_hour = config->start_hour;
    storage.start_minute = config->start_minute;

    storage.end_hour = config->end_hour;
    storage.end_minute = config->end_minute;

    EEPROM_WriteBlock(
        SCHEDULE_EEPROM_ADDRESS,
        &storage,
        sizeof(storage)
    );

    current_schedule = *config;

    return 1;
}


uint8_t SCHEDULE_SYNC_Get(
    ScheduleConfig *config
)
{
    *config = current_schedule;

    return 1;
}


void SCHEDULE_SYNC_Init(void)
{
    if (!SCHEDULE_SYNC_Load(&current_schedule))
    {
        current_schedule.enabled = 0;

        current_schedule.start_hour = 0;
        current_schedule.start_minute = 0;

        current_schedule.end_hour = 0;
        current_schedule.end_minute = 0;
    }
}

/* 현재 시각이 예약 감시 시간에 포함되는지 판정 */
uint8_t SCHEDULE_SYNC_IsWithinTime(
    uint8_t hour,
    uint8_t minute
)
{
    uint16_t now;
    uint16_t start;
    uint16_t end;

    /* 현재 시각 유효성 검사 */
    if (hour > 23 || minute > 59)
        return 0;

    /*
     * 예약 기능이 비활성화된 경우
     * 시간 제한 없이 감시 허용
     */
    if (current_schedule.enabled == 0)
        return 1;

    /* 시:분을 자정 기준 분 단위로 변환 */
    now =
        (uint16_t)hour * 60U + minute;

    start =
        (uint16_t)current_schedule.start_hour * 60U
        + current_schedule.start_minute;

    end =
        (uint16_t)current_schedule.end_hour * 60U
        + current_schedule.end_minute;

    /*
     * 시작 시간과 종료 시간이 같으면
     * 감시 시간 제한 없음
     */
    if (start == end)
        return 1;

    /*
     * 일반적인 시간 구간
     * 예: 08:00 ~ 18:00
     */
    if (start < end)
    {
        if (now >= start && now < end)
            return 1;

        return 0;
    }

    /*
     * 자정을 통과하는 시간 구간
     * 예: 22:00 ~ 06:00
     */
    if (now >= start || now < end)
        return 1;

    return 0;
}