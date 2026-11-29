
#include "app/ecu_app.h"

#include <stdbool.h>
#include <stdint.h>

#include "main.h"

#include "app/app_tasks.h"
#include "app/console.h"
#include "app/led_blink.h"
#include "app/signals.h"

#include "hal/exti.h"
#include "hal/gpio.h"
#include "hal/log.h"
#include "hal/timer.h"
#include "hal/uart.h"
#include "app/adxl345.h"

#include "os/sched.h"
#include "app/pwm_demo.h"
#include "hal/pwm.h"
#include "app/motor_control.h"
#include "hal/adc.h"
#include "app/sensor.h"
#include "hal/spi.h"
/* Private application data */
static console_t s_console;
static can_frame_t s_frame;
static uint32_t s_last_adc_print_ms = 0U;
static bool s_adxl345_ready = false;
static uint32_t s_last_adxl345_ms = 0U;
/* Select which application module controls TIM15. */
typedef enum
{
    ECU_OUTPUT_PWM_DEMO,
    ECU_OUTPUT_MOTOR
} ecu_output_mode_t;

static ecu_output_mode_t s_output_mode =
    ECU_OUTPUT_PWM_DEMO;

/* Our periodic task table */
static sched_task_t s_tasks[] =
{
    {10U,  0U, Task_Read},
    {100U, 0U, Task_Status}
};

/* Process completed UART commands */
static void App_HandleCommand(console_command_t cmd)
{
    switch (cmd)
    {
        case CMD_LED_ON:
            mini_ecu_led_write(true);
            break;

        case CMD_LED_OFF:
            mini_ecu_led_write(false);
            break;
        
        case CMD_PWM_SET:
        case CMD_PWM_AUTO:
            log_print("ERROR: PWM demo disabled\r\n");
            return;
       case CMD_MOTOR_SET:

                /* Reject motor requests during an ECU fault. */
                if (App_GetState() == ECU_STATE_FAULT)
                {
                    log_print("ERROR: ECU FAULT\r\n");
                    return;
                }

                /* Switch from the LED demo to motor control. */
                if (s_output_mode != ECU_OUTPUT_MOTOR)
                {
                    /* Clear the previous demo duty before motor ramping. */
                    if (!pwm_set_duty_percent(0U))
                    {
                        log_print("ERROR: PWM unavailable\r\n");
                        return;
                    }

                    MotorControl_Init(timer_get_ms());
                    s_output_mode = ECU_OUTPUT_MOTOR;
                }

                if (MotorControl_SetTarget(
                        s_console.motor_duty_percent))
                {
                    log_print(
                        "OK: Motor target: %u%%\r\n",
                        (unsigned int)s_console.motor_duty_percent);
                }
                else
                {
                    log_print("ERROR: Motor command rejected\r\n");
                }

                return;

            case CMD_MOTOR_STOP:

                if (s_output_mode != ECU_OUTPUT_MOTOR)
                {
                    log_print("ERROR: Motor mode not active\r\n");
                    return;
                }

                /* Request a gradual stop during normal operation. */
                if (MotorControl_SetTarget(0U))
                {
                    log_print("OK: Motor stop requested\r\n");
                }
                else
                {
                    log_print("ERROR: Motor stop request rejected\r\n");
                }

                return;

            case CMD_MOTOR_STATUS:

                if (s_output_mode == ECU_OUTPUT_MOTOR)
                {
                    log_print(
                        "Motor target: %u%%\r\n"
                        "Motor applied: %u%%\r\n",
                        (unsigned int)MotorControl_GetTarget(),
                        (unsigned int)MotorControl_GetAppliedDuty());
                }
                else
                {
                    log_print("Motor mode inactive\r\n");
                }

                return;



        default:
            break;
    }

    bool led_on =
        (HAL_GPIO_ReadPin(LED_STATUS_GPIO_Port,
                          LED_STATUS_Pin) == GPIO_PIN_SET);

    const char *response = console_response(cmd, led_on);

    if (cmd == CMD_STATUS)
    {
        log_print("%s\r\nECU State: %s\r\n",
                  response, App_GetStateText());
    }
    else
    {
        log_print("%s\r\n", response);
    }
}

/* Initialize application modules */
void App_Init(void)
{
    gpio_init();
    mini_ecu_led_write(false);

    uart_rx_init();
    console_init(&s_console);

    signals_init(&s_frame);
    App_Tasks_Init(&s_frame);

    if (!timer_start())
    {
        log_print("[ERROR] TIM7 start failed\r\n");
        Error_Handler();
    }
    s_last_adc_print_ms = timer_get_ms();

    led_blink_init();

    sched_init(s_tasks,
               sizeof(s_tasks) / sizeof(s_tasks[0]),
               timer_get_ms());

    log_print("[INFO] Mini ECU STM32L4 started\r\n");
    // Start PWM with zero duty.
    if (!pwm_start())
    {
        Error_Handler();
    }

    // Initialize motor control.
    MotorControl_Init(timer_get_ms());

    // Select motor control mode.
    s_output_mode = ECU_OUTPUT_MOTOR;
/* Calibrate ADC1 before its first conversion */
   if (!adc_init())
    {
    log_print("[ERROR] ADC calibration failed\r\n");
    Error_Handler();
   }

   log_print("[INFO] ADC1 calibrated\r\n");
   /* Initialize ADXL345 */
s_adxl345_ready = ADXL345_Init();

if (s_adxl345_ready)
{
    uint8_t power_ctl = 0U;

    if (ADXL345_ReadRegister(0x2DU, &power_ctl))
    {
        log_print(
            "[ADXL345] POWER_CTL = 0x%02X\r\n",
            (unsigned int)power_ctl
        );
    }

    log_print(
        "[ADXL345] Measurement mode enabled\r\n"
    );
}
else
{
    log_print(
        "[ADXL345] Initialization failed\r\n"
    );
}

s_last_adxl345_ms = timer_get_ms();

   }
  



/* Called repeatedly by main */
void App_Process(void)
{
    uint8_t rx_byte;

    uart_rx_poll();

    while (uart_read_byte(&rx_byte))
    {
        console_command_t cmd =
            console_process_char(&s_console, (char)rx_byte);

        if (cmd != CMD_NONE)
        {
            App_HandleCommand(cmd);
        }
    }

    uint32_t now_ms = timer_get_ms();

    bool button_high =
        (HAL_GPIO_ReadPin(BUTTON_USER_GPIO_Port,
                          BUTTON_USER_Pin) == GPIO_PIN_SET);

    Exti_Process(now_ms, button_high);

    sched_run(now_ms);
    /* ADC diagnostic display every 500 ms */
    if ((uint32_t)(now_ms - s_last_adc_print_ms) >= 500U)
    {
        s_last_adc_print_ms = now_ms;

        /* uint16_t adc_value = 0U;
        log_print("[ADC] Raw = %u\r\n",
                              (unsigned int)adc_value);
        if (Sensor_GetRaw(&adc_value))
        {
            log_print("[ADC] Raw = %u\r\n",
                      (unsigned int)adc_value);
        }
        else
        {
            log_print("[ADC] Read error\r\n");
        }*/
    }


    
    led_blink_process();

/* Allow only the selected module to control PWM. */
    if (s_output_mode == ECU_OUTPUT_MOTOR)
    {
        MotorControl_Process(now_ms);
    }
    else
    {
        PwmDemo_Process(now_ms);
    }
    /* Read ADXL345 every 200 ms */
uint32_t adxl_now_ms = timer_get_ms();

if (s_adxl345_ready &&
    (uint32_t)(adxl_now_ms - s_last_adxl345_ms)
        >= 2000U)
{
    s_last_adxl345_ms = adxl_now_ms;

    adxl345_axes_t axes;

    if (ADXL345_ReadXYZ(&axes))
    {
        /* Approximate conversion: 3.9 mg/LSB */
        int32_t x_mg = ((int32_t)axes.x * 39L) / 10L;
        int32_t y_mg = ((int32_t)axes.y * 39L) / 10L;
        int32_t z_mg = ((int32_t)axes.z * 39L) / 10L;

        log_print(
            "[ADXL345] X=%ld mg | Y=%ld mg | Z=%ld mg\r\n",
            (long)x_mg,
            (long)y_mg,
            (long)z_mg
        );
    }
    else
    {
        log_print(
            "[ADXL345] SPI read error\r\n"
        );
    }
}

}
