#include "event_sync.h"

#include "communication/hc06.h"
#include "communication/pc_monitor.h"

/* 이전 이벤트 상태 */
static OccupancyState previous_occupancy = OCCUPANCY_NORMAL;
static TemperatureState previous_temperature = TEMP_NORMAL;
static CollisionState previous_collision = COLLISION_NORMAL;


/* Bluetooth 이벤트 송신 */
static void EVENT_SYNC_SendBluetooth(const char *data)
{
    PCMON_LogBluetoothTx(data);
    HC06_SendString(data);
}


/* 초기화 */
void EVENT_SYNC_Init(void)
{
    EVENT_SYNC_ResetAll();
}


/* 뒷좌석 이벤트 상태 초기화 */
void EVENT_SYNC_ResetSeat(void)
{
    previous_occupancy = OCCUPANCY_NORMAL;
}


/* 온도 이벤트 상태 초기화 */
void EVENT_SYNC_ResetTemperature(void)
{
    previous_temperature = TEMP_NORMAL;
}


/* 충돌 이벤트 상태 초기화 */
void EVENT_SYNC_ResetCollision(void)
{
    previous_collision = COLLISION_NORMAL;
}


/* 전체 이벤트 상태 초기화 */
void EVENT_SYNC_ResetAll(void)
{
    EVENT_SYNC_ResetSeat();
    EVENT_SYNC_ResetTemperature();
    EVENT_SYNC_ResetCollision();
}


/* 이벤트 상태 비교 및 송신 */
void EVENT_SYNC_Update(
    OccupancyState occupancy,
    TemperatureState temperature,
    CollisionState collision
)
{
    char response[24];

    /*
     * 1. 뒷좌석 이벤트
     */

    if (occupancy != previous_occupancy)
    {
        if (occupancy == OCCUPANCY_OBJECT)
        {
            EVENT_SYNC_SendBluetooth("$EV,SEAT,O\n");
        }
        else if (occupancy == OCCUPANCY_OCCUPANT)
        {
            EVENT_SYNC_SendBluetooth("$EV,SEAT,P\n");
        }

        previous_occupancy = occupancy;
    }


    /*
     * 2. 온도 이벤트
     */

    if (temperature != previous_temperature)
    {
        if (temperature == TEMP_WARNING)
        {
            snprintf(
                response,
                sizeof(response),
                "$EV,TEMP,W\n"
            );

            EVENT_SYNC_SendBluetooth(response);
        }
        else if (temperature == TEMP_DANGER)
        {
            snprintf(
                response,
                sizeof(response),
                "$EV,TEMP,D\n"
            );

            EVENT_SYNC_SendBluetooth(response);
        }

        previous_temperature = temperature;
    }


    /*
     * 3. 충돌 이벤트
     */

    if (collision != previous_collision)
    {
        if (collision == COLLISION_DETECTED)
        {
            EVENT_SYNC_SendBluetooth("$EV,COL,C\n");
        }

        previous_collision = collision;
    }
}