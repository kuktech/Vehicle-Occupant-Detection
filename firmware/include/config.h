#ifndef CONFIG_H
#define CONFIG_H

/* Clock */
#ifndef F_CPU
#error "F_CPU is not defined"
#endif

typedef enum
{
    SYSTEM_MODE_UNKNOWN = 0,
    SYSTEM_MODE_DRIVING,
    SYSTEM_MODE_STANDBY,
    SYSTEM_MODE_MONITORING
} SystemMode;

/* Occupancy Detection State */
typedef enum
{
    OCCUPANCY_NORMAL = 0,
    OCCUPANCY_OBJECT,
    OCCUPANCY_OCCUPANT,
    OCCUPANCY_CHECK
} OccupancyState;

/* Temperature State */
typedef enum
{
    TEMP_NORMAL = 0,
    TEMP_WARNING,
    TEMP_DANGER
} TemperatureState;

/* Collision State */
typedef enum
{
    COLLISION_NORMAL = 0,
    COLLISION_DETECTED
} CollisionState;

/* Ignition State */
typedef enum
{
    IGNITION_UNKNOWN = 0,
    IGNITION_OFF,
    IGNITION_ON
} IgnitionState;

/* Ultrasonic Occupancy Detection */
#define US_BASELINE_DISTANCE_TENTHS_CM    73U   /* 빈 좌석 기준거리: 8.3cm = 83 (0.1cm 단위) */
#define US_DETECTION_THRESHOLD_TENTHS_CM  5U    /* 감지 임계거리: 0.5cm = 5 (0.1cm 단위) */
#define US_DETECTION_VALID_TIME_MS        1000U /* 감지 유효 시간 */
#define US_SAMPLE_INTERVAL_MS             200U  /* 초음파 측정 주기 */

/* HC-SR04 */
#define US_TRIG_DDR     DDRC
#define US_TRIG_PORT    PORTC
#define US_TRIG_PIN     PC4

#define US_ECHO_DDR     DDRC
#define US_ECHO_PORT    PORTC
#define US_ECHO_PIN     PC5

/* HC-SR501 */
#define PIR_DDR         DDRE
#define PIR_PORT        PORTE
#define PIR_PIN         PE6

/* Temperature Detection */
#define TEMP_WARNING_THRESHOLD_TENTHS_C    300U
#define TEMP_DANGER_THRESHOLD_TENTHS_C     330U

#define TEMP_STATUS_CONFIRM_TIME_MS        5000U

#define TEMP_STATUS_SAMPLE_INTERVAL_MS     US_SAMPLE_INTERVAL_MS

/* Collision Sensor */

#define COLLISION_DDR       DDRE
#define COLLISION_PORT      PORTE
#define COLLISION_PIN       PE7

/* 센서 감지 출력 극성 */
#define COLLISION_ACTIVE_LOW       0
#define COLLISION_ACTIVE_HIGH      1

#define COLLISION_ACTIVE_LEVEL     COLLISION_ACTIVE_LOW

/* RGB LED HW-479 */
#define RGB_LED_DDR     DDRC
#define RGB_LED_PORT    PORTC

#define RGB_LED_R_PIN   PC1
#define RGB_LED_G_PIN   PC2
#define RGB_LED_B_PIN   PC3
/* LED 출력 극성 */
#define RGB_LED_ACTIVE_HIGH  1
#define RGB_LED_ACTIVE_LOW   0
#define RGB_LED_ACTIVE_LEVEL RGB_LED_ACTIVE_HIGH
/* LED 점멸 반주기 */
#define LED_BLINK_INTERVAL_MS 600U

/* Buzzer */
#define BUZZER_FREQUENCY_HZ       1000U
#define BUZZER_ON_INTERVAL_MS      400U
#define BUZZER_OFF_INTERVAL_MS     400U

/* Door Switch KW-10R */
#define DOOR_DDR        DDRE
#define DOOR_PORT       PORTE
#define DOOR_PIN        PE5
/* 문 닫힘 판정 극성 */
#define DOOR_CLOSED_ACTIVE_LOW    0
#define DOOR_CLOSED_ACTIVE_HIGH   1

#define DOOR_CLOSED_ACTIVE_LEVEL DOOR_CLOSED_ACTIVE_LOW

/* Ignition Switch ELB060672 */
#define IGNITION_ADC_CHANNEL       2U
#define IGNITION_ADC_PIN           PF2
/* 시동 판정 임계값 */
#define IGNITION_ADC_ON_THRESHOLD  1000U
#define IGNITION_ADC_OFF_THRESHOLD 20U

/* Motor Driver MDD3A */
/* M1A: 방향 제어용 LOW 고정 */
#define MOTOR_DIR_DDR          DDRB
#define MOTOR_DIR_PORT         PORTB
#define MOTOR_DIR_PIN          PB4

/* M1B: Timer1 OC1A PWM */
#define MOTOR_PWM_DDR          DDRB
#define MOTOR_PWM_PORT         PORTB
#define MOTOR_PWM_PIN          PB5

/* PWM 설정 */
#define MOTOR_PWM_TOP          1842U
#define MOTOR_PWM_DUTY_PERCENT 40U

/* LCD */
#define LCD_WDATA PORTA     // LCD 데이터 포트 정의
#define LCD_WINST PORTA
#define LCD_CTRL PORTG      // LCD 제어 신호 정의

#define LCD_EN 0            // Enable 신호
#define LCD_RW 1            // 데이터(1)/명령어(0)
#define LCD_RS 2            // 읽기(1)/쓰기(0)

#define On 1                // 불리언 상수 정의
#define Off 0

#define RIGHT 1
#define LEFT 0

#endif