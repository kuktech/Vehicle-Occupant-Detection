#ifndef DRIVERS_H
#define DRIVERS_H

#include "ui/lcd.h"
#include "communication/pc_monitor.h"

#include "drivers/sensors/pir.h"
#include "drivers/sensors/ultrasonic.h"
#include "drivers/sensors/temperature.h"
#include "drivers/sensors/collision.h"
#include "drivers/led/rgb_led.h"
#include "drivers/buzzer/buzzer.h"

#include "drivers/switches/door_switch.h"
#include "drivers/switches/ignition_switch.h"

#include "logic/occupancy.h"
#include "logic/temperature_status.h"
#include "logic/collision_status.h"
#include "logic/led_status.h"
#include "logic/buzzer_status.h"
#include "logic/system_status.h"
#endif /* DRIVERS_H */