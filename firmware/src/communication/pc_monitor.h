#ifndef PC_MONITOR_H
#define PC_MONITOR_H

#include "common.h"
#include "drivers/sensors/ultrasonic.h"

void PCMON_Init(void);

void PCMON_Update(OccupancyState occupancy_state,
                  US_Status us_status,
                  uint16_t distance_tenths_cm,
                  uint8_t pir_state,
                  uint16_t temperature_tenths_c,
                  TemperatureState temperature_status,
                  CollisionState collision_status);

void PCMON_UpdateSystemStatus(
    SystemMode system_mode,
    IgnitionState ignition_state,
    uint8_t door_closed
                    );

/* HC-06 Bluetooth 통신 로그 */
void PCMON_LogBluetoothRx(const char *data);
void PCMON_LogBluetoothTx(const char *data);
#endif