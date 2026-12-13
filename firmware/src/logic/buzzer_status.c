#include "buzzer_status.h"
#include "drivers/buzzer/buzzer.h"

typedef enum
{
    BUZZER_PHASE_ON = 0,
    BUZZER_PHASE_OFF
} BuzzerPhase;

static BuzzerPhase current_phase = BUZZER_PHASE_OFF;

static uint16_t elapsed_ms = 0;


void BUZZER_STATUS_Init(void)
{
    current_phase = BUZZER_PHASE_OFF;
    elapsed_ms = 0;

    BUZZER_Stop();
}


void BUZZER_STATUS_Update(
    TemperatureState temperature_status
)
{
    /* 화재 위험 상태가 아니면 부저 정지 */
    if (temperature_status != TEMP_DANGER)
    {
        current_phase = BUZZER_PHASE_OFF;
        elapsed_ms = 0;

        BUZZER_Stop();

        return;
    }

    elapsed_ms += US_SAMPLE_INTERVAL_MS;

    /* 울림 구간 */
    if (current_phase == BUZZER_PHASE_ON)
    {
        if (elapsed_ms >= BUZZER_ON_INTERVAL_MS)
        {
            elapsed_ms = 0;
            current_phase = BUZZER_PHASE_OFF;

            BUZZER_Stop();
        }
    }

    /* 정지 구간 */
    else
    {
        if (elapsed_ms >= BUZZER_OFF_INTERVAL_MS)
        {
            elapsed_ms = 0;
            current_phase = BUZZER_PHASE_ON;

            BUZZER_StartTone(BUZZER_FREQUENCY_HZ);
        }
    }
}