
#include "app/app_tasks.h"
#include "app/signals.h"
#include "hal/exti.h"
#include <stddef.h>
#include "hal/gpio.h"
#include "app/sensor.h"
#include "hal/adc.h"
#include "app/motor_control.h"
#include "hal/log.h"
#include "stm32l4xx_hal.h"

#define ADC_MAX_VALUE 4095U
#define ADC_MOTOR_TEST_MAX_PERCENT 100U

#define ADC_DMA_LED_TEST 1
#define ADC_LED_THRESHOLD 2048U

static bool s_adc_error_latched = false;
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
    Sensor_Init();
    s_adc_error_latched = false;
}

/* Periodic task: every 10 ms */

/* Periodic task: every 10 ms */
void Task_Read(void)
{
    /* Preserve existing speed signal reading */
    if (s_frame != NULL)
    {
        s_speed = signals_get_speed(s_frame);
    }

    /* Do not process ADC during ECU fault */
    if (App_GetState() == ECU_STATE_FAULT ||
        s_adc_error_latched)
    {
#if ADC_DMA_LED_TEST
        mini_ecu_led_write(false);
#endif
        return;
    }

    uint16_t adc_value = 0U;

    /* Update sensor cache from DMA buffer */

    /* Measure CPU cycles for reading the DMA sample */
    uint32_t start_cycles = DWT->CYCCNT;

    Sensor_Sample();
    bool sample_ok = Sensor_GetRaw(&adc_value);

    uint32_t elapsed_cycles =
        DWT->CYCCNT - start_cycles;

    /* Print one measurement every 100 task executions */
    static uint32_t measure_count = 0U;

    measure_count++;

    if (measure_count >= 100U)
    {
        measure_count = 0U;

        log_print(
            "[DMA CPU] Read = %lu cycles\r\n",
            (unsigned long)elapsed_cycles
        );
    }
    /* Read the latest ADC measurement */
    if (!sample_ok)
    {
        /* First DMA sample may not be ready */
        if (!adc_dma_has_error())
        {
            return;
        }

        /* Actual ADC/DMA error */
        s_adc_error_latched = true;

#if ADC_DMA_LED_TEST

        mini_ecu_led_write(false);

#else

        MotorControl_Stop();

#endif

        log_print("[ERROR] ADC DMA failed\r\n");
        return;
    }

#if ADC_DMA_LED_TEST

    /* LED ON if ADC >= 2048 */
    mini_ecu_led_write(
        adc_value >= ADC_LED_THRESHOLD
    );

#else

    /* Convert ADC to motor percentage */
    uint8_t motor_percent =
        (uint8_t)(
            ((uint32_t)adc_value *
             ADC_MOTOR_TEST_MAX_PERCENT +
             ADC_MAX_VALUE / 2U)
            / ADC_MAX_VALUE
        );

    /* Send target to motor controller */
    if (!MotorControl_SetTarget(motor_percent))
    {
        s_adc_error_latched = true;
        MotorControl_Stop();

        log_print("[ERROR] Motor target rejected\r\n");
    }

#endif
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
