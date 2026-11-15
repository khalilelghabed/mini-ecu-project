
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

/* Private application data */
static console_t s_console;
static can_frame_t s_frame;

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
}
