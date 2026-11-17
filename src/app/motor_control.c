
#include "app/motor_control.h"
#include "app/app_tasks.h"
#include "hal/pwm.h"

/* Motor duty ramp configuration. */
#define MOTOR_RAMP_PERIOD_MS 100U
#define MOTOR_RAMP_STEP_PERCENT 5U

/* Private motor-control variables. */
static uint8_t s_target_duty = 0U;
static uint8_t s_applied_duty = 0U;
static uint32_t s_last_update_ms = 0U;
static bool s_initialized = false;

/* Initialize the motor-control variables. */
void MotorControl_Init(uint32_t now_ms)
{
    s_target_duty = 0U;
    s_applied_duty = 0U;
    s_last_update_ms = now_ms;
    s_initialized = true;
}

/* Set the requested motor PWM duty cycle. */
bool MotorControl_SetTarget(uint8_t duty_percent)
{
    if (!s_initialized || duty_percent > 100U)
    {
        return false;
    }

    /* Reject motor commands when the ECU is in FAULT. */
    if (App_GetState() == ECU_STATE_FAULT)
    {
        return false;
    }

    s_target_duty = duty_percent;

    return true;
}

/* Gradually move the applied duty toward the target. */
void MotorControl_Process(uint32_t now_ms)
{
    if (!s_initialized)
    {
        return;
    }

    /* Stop immediately when the ECU enters FAULT. */
    if (App_GetState() == ECU_STATE_FAULT)
    {
        MotorControl_Stop();
        return;
    }

    /* Update the duty cycle every 100 ms. */
    if ((uint32_t)(now_ms - s_last_update_ms)
        < MOTOR_RAMP_PERIOD_MS)
    {
        return;
    }

    s_last_update_ms += MOTOR_RAMP_PERIOD_MS;

    uint8_t next_duty = s_applied_duty;

    /* Increase the duty cycle without exceeding the target. */
    if (s_applied_duty < s_target_duty)
    {
        uint8_t difference = s_target_duty - s_applied_duty;

        if (difference <= MOTOR_RAMP_STEP_PERCENT)
        {
            next_duty = s_target_duty;
        }
        else
        {
            next_duty += MOTOR_RAMP_STEP_PERCENT;
        }
    }

    /* Decrease the duty cycle without going below the target. */
    else if (s_applied_duty > s_target_duty)
    {
        uint8_t difference = s_applied_duty - s_target_duty;

        if (difference <= MOTOR_RAMP_STEP_PERCENT)
        {
            next_duty = s_target_duty;
        }
        else
        {
            next_duty -= MOTOR_RAMP_STEP_PERCENT;
        }
    }

    /* Update TIM15 only when the duty cycle changes. */
    if (next_duty != s_applied_duty)
    {
        if (pwm_set_duty_percent(next_duty))
        {
            s_applied_duty = next_duty;
        }
    }
}

/* Return the requested motor duty cycle. */
uint8_t MotorControl_GetTarget(void)
{
    return s_target_duty;
}

/* Return the duty cycle currently applied to PWM. */
uint8_t MotorControl_GetAppliedDuty(void)
{
    return s_applied_duty;
}

/* Stop the motor command immediately without a ramp. */
void MotorControl_Stop(void)
{
    s_target_duty = 0U;
    s_applied_duty = 0U;

    if (s_initialized)
    {
        (void)pwm_set_duty_percent(0U);
    }
}
