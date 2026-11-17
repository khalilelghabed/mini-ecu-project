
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

#include "os/sched.h"
#include "app/pwm_demo.h"
#include "hal/pwm.h"
#include "app/motor_control.h"

/* Private application data */
static console_t s_console;
static can_frame_t s_frame;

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

 
            /* Prevent switching while the motor is still running. */
            if (s_output_mode == ECU_OUTPUT_MOTOR &&
                (MotorControl_GetTarget() != 0U ||
                MotorControl_GetAppliedDuty() != 0U))
            {
                log_print(
                    "ERROR: Send motor stop and wait for 0%%\r\n");
                return;
            }

            /* Apply the requested PWM duty cycle. */
            if (PwmDemo_SetManualDuty(
                    s_console.pwm_duty_percent))
            {
                s_output_mode = ECU_OUTPUT_PWM_DEMO;

                log_print(
                    "OK: PWM duty cycle: %u%%\r\n",
                    (unsigned int)s_console.pwm_duty_percent);
            }
            else
            {
                log_print(
                    "ERROR: PWM unavailable or ECU FAULT\r\n");
            }

            return;
            
        case CMD_PWM_AUTO:

                     /* Prevent switching while the motor is still running. */
                    if (s_output_mode == ECU_OUTPUT_MOTOR &&
                        (MotorControl_GetTarget() != 0U ||
                        MotorControl_GetAppliedDuty() != 0U))
                    {
                        log_print(
                            "ERROR: Send motor stop and wait for 0%%\r\n");
                        return;
                    }

                    /* Restart automatic LED brightness control. */
                    if (PwmDemo_SetAuto(timer_get_ms()))
                    {
                        s_output_mode = ECU_OUTPUT_PWM_DEMO;

                        log_print(
                            "OK: PWM automatic mode enabled\r\n");
                    }
                    else
                    {
                        log_print(
                            "ERROR: PWM unavailable or ECU FAULT\r\n");
                    }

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

    led_blink_init();

    sched_init(s_tasks,
               sizeof(s_tasks) / sizeof(s_tasks[0]),
               timer_get_ms());

    log_print("[INFO] Mini ECU STM32L4 started\r\n");
    if (!PwmDemo_Init(timer_get_ms()))
    {
        log_print("[ERROR] PWM start failed\r\n");
    }
    /* Initialize the motor controller without activating it. */
    MotorControl_Init(timer_get_ms());

     s_output_mode = ECU_OUTPUT_PWM_DEMO;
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

}
