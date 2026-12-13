#ifndef LED_STATUS_H
#define LED_STATUS_H

#include "common.h"
#include "drivers/led/rgb_led.h"
#include "logic/occupancy.h"

/* LED 상태 초기화 */
void LED_STATUS_Init(void);

/* 현재 센서 상태에 따른 LED 출력 결정 */
RGB_LED_Color LED_STATUS_Update(
    OccupancyState occupancy_status,
    TemperatureState temperature_status
);

#endif