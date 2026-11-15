
#include "app/app_tasks.h"
#include "app/signals.h"
#include "hal/exti.h"
#include <stddef.h>
#include "hal/gpio.h"
/* Private application data */
static can_frame_t *s_frame = NULL;
static uint16_t s_speed = 0U;
static ecu_state_t s_state = ECU_STATE_NORMAL;

/* Initialize application tasks */
void App_Tasks_Init(can_frame_t *frame)
{
    s_frame = frame;
    s_speed = 0U;
    s_state = ECU_STATE_NORMAL;
}

/* Periodic task: every 10 ms */
void Task_Read(void)
{
    if (s_frame != NULL)
    {
        s_speed = signals_get_speed(s_frame);
    }
}

/* Periodic task: every 100 ms */
void Task_Status(void)
{
    if (Exti_TakeEmergencyEvent())
    {
        s_state = ECU_STATE_FAULT;

        if (s_frame != NULL)
        {
            signals_set_flag(s_frame, SIG_FLAG_FAULT);
        }
        mini_ecu_led_toggle();
    }
}

/* Return the current ECU state */
ecu_state_t App_GetState(void)
{
    return s_state;
}

/* Return the last sampled speed */
uint16_t App_GetSpeed(void)
{
    return s_speed;
}

/* Return the ECU state as text */
const char *App_GetStateText(void)
{
    return (s_state == ECU_STATE_FAULT)
           ? "FAULT" : "NORMAL";
}
