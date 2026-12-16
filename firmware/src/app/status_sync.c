#include "status_sync.h"

#include "communication/hc06.h"
#include "communication/pc_monitor.h"
#include "drivers/rtc/ds1307.h"

/* Bluetooth 전송 */
static void STATUS_SYNC_SendBluetooth(const char *data)
{
    PCMON_LogBluetoothTx(data);
    HC06_SendString(data);
}

/* 시스템 모드 변환 */
static char STATUS_SYNC_GetMode(SystemMode mode)
{
    switch (mode)
    {
        case SYSTEM_MODE_DRIVING:
            return 'I';

        case SYSTEM_MODE_MONITORING:
            return 'M';

        case SYSTEM_MODE_STANDBY:
            return 'S';

        default:
            return 'S';
    }
}

/* 뒷좌석 상태 변환 */
static char STATUS_SYNC_GetSeat(OccupancyState state)
{
    switch (state)
    {
        case OCCUPANCY_OBJECT:
            return 'O';

        case OCCUPANCY_OCCUPANT:
            return 'P';

        case OCCUPANCY_CHECK:
            return 'C';

        case OCCUPANCY_NORMAL:
        default:
            return 'N';
    }
}

/* 온도 상태 변환 */
static char STATUS_SYNC_GetTemperatureState(
    TemperatureState state
)
{
    switch (state)
    {
        case TEMP_WARNING:
            return 'W';

        case TEMP_DANGER:
            return 'D';

        case TEMP_NORMAL:
        default:
            return 'N';
    }
}

/* 현재 상태 전송 */
void STATUS_SYNC_Send(
    SystemMode mode,
    OccupancyState occupancy,
    uint16_t temperature,
    TemperatureState temperature_status,
    CollisionState collision_status
)
{
    RTC_Time time;

    char response[48];

    uint8_t hour = 0;
    uint8_t minute = 0;

    char collision;

    /* RTC 시간 읽기 */
    if (DS1307_GetTime(&time))
    {
        hour = time.hour;
        minute = time.minute;
    }

    /* 충돌 상태 */
    collision =
        (collision_status == COLLISION_DETECTED)
        ? '1'
        : '0';

    snprintf(
        response,
        sizeof(response),
        "$ST,%c,%c,%u,%c,%c,%02u%02u,0\n",
        STATUS_SYNC_GetMode(mode),
        STATUS_SYNC_GetSeat(occupancy),
        temperature,
        STATUS_SYNC_GetTemperatureState(temperature_status),
        collision,
        hour,
        minute
    );

    STATUS_SYNC_SendBluetooth(response);
}