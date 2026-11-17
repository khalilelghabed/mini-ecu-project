
#include "app/pwm_demo.h"
#include "app/app_tasks.h"
#include "hal/pwm.h"

/* Update brightness every 100 milliseconds. */
#define PWM_DEMO_PERIOD_MS 100U

/* Available PWM operating modes. */
typedef enum
{
    PWM_MODE_AUTO,
    PWM_MODE_MANUAL
} pwm_mode_t;

/* Private module variables. */
static pwm_mode_t s_mode = PWM_MODE_AUTO;
static uint32_t s_last_change_ms = 0U;
static uint8_t s_duty_percent = 0U;
static bool s_ready = false;

/* Start PWM at 0% in automatic mode. */
bool PwmDemo_Init(uint32_t now_ms)
{
    s_mode = PWM_MODE_AUTO;
    s_last_change_ms = now_ms;
    s_duty_percent = 0U;

    s_ready = pwm_start();

    return s_ready;
}

/* Set a fixed duty cycle requested through UART. */
bool PwmDemo_SetManualDuty(uint8_t duty_percent)
{
    if (!s_ready || duty_percent > 100U)
    {
        return false;
    }

    /* Do not allow PWM activation during ECU FAULT. */
    if (App_GetState() == ECU_STATE_FAULT)
    {
        return false;
    }

    if (!pwm_set_duty_percent(duty_percent))
    {
        return false;
    }

    s_duty_percent = duty_percent;
    s_mode = PWM_MODE_MANUAL;

    return true;
}

/* Restart the automatic brightness progression at 0%. */
bool PwmDemo_SetAuto(uint32_t now_ms)
{
    if (!s_ready || App_GetState() == ECU_STATE_FAULT)
    {
        return false;
    }

    if (!pwm_set_duty_percent(0U))
    {
        return false;
    }

    s_duty_percent = 0U;
    s_last_change_ms = now_ms;
    s_mode = PWM_MODE_AUTO;

    return true;
}

/* Update PWM according to the mode and ECU state. */
void PwmDemo_Process(uint32_t now_ms)
{
    if (!s_ready)
    {
        return;
    }

    /* Safety priority: disable PWM during ECU FAULT. */
    if (App_GetState() == ECU_STATE_FAULT)
    {
        (void)pwm_set_duty_percent(0U);
        return;
    }

    /* Keep the last requested duty in manual mode. */
    if (s_mode == PWM_MODE_MANUAL)
    {
        return;
    }

    /* Update the brightness every 100 ms in AUTO mode. */
    if ((uint32_t)(now_ms - s_last_change_ms)
        >= PWM_DEMO_PERIOD_MS)
    {
        s_last_change_ms += PWM_DEMO_PERIOD_MS;

        /* Increase brightness by 5%, then restart at 0%. */
        if (s_duty_percent >= 100U)
        {
            s_duty_percent = 0U;
        }
        else
        {
            s_duty_percent += 5U;
        }

        (void)pwm_set_duty_percent(s_duty_percent);
    }
}
