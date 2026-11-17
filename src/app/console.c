
#include "console.h"
#include <stdio.h>
#include <string.h>

/* Initialize the console and clear the input buffer. */
void console_init(console_t *console)
{
    if (console == NULL)
    {
        return;
    }

    console->state = CONSOLE_WAITING;
    console->buffer[0] = '\0';
    console->length = 0U;
    console->pwm_duty_percent = 0U;
    console->motor_duty_percent = 0U;
}

/* Identify the command entered by the user. */
static console_command_t console_parse(console_t *console,const char *line)
{
    if (strcmp(line, "led on") == 0)
    {
        return CMD_LED_ON;
    }

    if (strcmp(line, "led off") == 0)
    {
        return CMD_LED_OFF;
    }

    if (strcmp(line, "status") == 0)
    {
        return CMD_STATUS;
    }

    if (strcmp(line, "version") == 0)
    {
        return CMD_VERSION;
    }
    if (strcmp(line, "pwm auto") == 0)
    {
        return CMD_PWM_AUTO;
    }
    if (strncmp(line, "pwm ", 4U) == 0)
    {
        const char *digits = line + 4;
        uint16_t value = 0U;

        /* Reject an empty numerical argument. */
        if (*digits == '\0')
        {
            return CMD_PWM_INVALID;
        }

        /* Convert decimal characters into a number. */
        while (*digits != '\0')
        {
            if (*digits < '0' || *digits > '9')
            {
                return CMD_PWM_INVALID;
            }

            value = (uint16_t)(
                value * 10U + (uint16_t)(*digits - '0'));

            /* Reject values outside the PWM range. */
            if (value > 100U)
            {
                return CMD_PWM_INVALID;
            }

            digits++;
        }

        console->pwm_duty_percent = (uint8_t)value;

        return CMD_PWM_SET;
    }

    /* Reject malformed commands beginning with "pwm". */
    if (strncmp(line, "pwm", 3U) == 0)
    {
        return CMD_PWM_INVALID;
    }

/* Recognize the motor stop command. */
if (strcmp(line, "motor stop") == 0)
{
    return CMD_MOTOR_STOP;
}

/* Recognize the motor status command. */
if (strcmp(line, "motor status") == 0)
{
    return CMD_MOTOR_STATUS;
}

/* Extract the percentage from a motor command. */
if (strncmp(line, "motor ", 6U) == 0)
{
    const char *digits = line + 6;
    uint16_t value = 0U;

    if (*digits == '\0')
    {
        return CMD_MOTOR_INVALID;
    }

    /* Convert ASCII digits into a percentage. */
    while (*digits != '\0')
    {
        if (*digits < '0' || *digits > '9')
        {
            return CMD_MOTOR_INVALID;
        }

        value = (uint16_t)(
            value * 10U + (uint16_t)(*digits - '0'));

        if (value > 100U)
        {
            return CMD_MOTOR_INVALID;
        }

        digits++;
    }

    console->motor_duty_percent = (uint8_t)value;

    return CMD_MOTOR_SET;
}

/* Reject malformed motor commands. */
if (strncmp(line, "motor", 5U) == 0)
{
    return CMD_MOTOR_INVALID;
}


    return CMD_UNKNOWN;
}

/* Receive characters and build a complete UART command. */
console_command_t console_process_char(console_t *console, char character)
{
    if (console == NULL)
    {
        return CMD_NONE;
    }

    switch (console->state)
    {
        case CONSOLE_WAITING:

            /* Ignore newline and backspace when the buffer is empty. */
            if (character == '\r' || character == '\n' ||
                character == '\b' || character == '\x7F')
            {
                return CMD_NONE;
            }

            /* Start receiving a new command. */
            console->buffer[0] = character;
            console->length = 1U;
            console->buffer[1] = '\0';
            console->state = CONSOLE_RECEIVING;
            break;

        case CONSOLE_RECEIVING:

            /* Parse the command when Enter is pressed. */
            if (character == '\r' || character == '\n')
            {
                console_command_t cmd = console_parse(console, console->buffer);

                console->state = CONSOLE_WAITING;
                console->length = 0U;
                console->buffer[0] = '\0';

                return cmd;
            }

            /* Remove the last character when Backspace is pressed. */
            if (character == '\b' || character == '\x7F')
            {
                if (console->length > 0U)
                {
                    console->length--;
                    console->buffer[console->length] = '\0';
                }

                if (console->length == 0U)
                {
                    console->state = CONSOLE_WAITING;
                }

                return CMD_NONE;
            }

            /* Prevent buffer overflow and reserve space for '\0'. */
            if (console->length >= CONSOLE_BUFFER_SIZE - 1U)
            {
                console->state = CONSOLE_DISCARDING;
                return CMD_NONE;
            }

            /* Add the received character to the buffer. */
            console->buffer[console->length] = character;
            console->length++;
            console->buffer[console->length] = '\0';
            break;

        case CONSOLE_DISCARDING:

            /* Ignore an oversized command until Enter is pressed. */
            if (character == '\r' || character == '\n')
            {
                console->state = CONSOLE_WAITING;
                console->length = 0U;
                console->buffer[0] = '\0';

                return CMD_TOO_LONG;
            }

            return CMD_NONE;

        default:
            break;
    }

    return CMD_NONE;
}

/* Return the UART response for a completed command. */
const char *console_response(console_command_t cmd, bool led_on)
{
    switch (cmd)
    {
        case CMD_LED_ON:
            return "OK: LED ON";

        case CMD_LED_OFF:
            return "OK: LED OFF";

        case CMD_STATUS:
            if (led_on)
            {
                return "LED: ON";
            }
            return "LED: OFF";

        case CMD_VERSION:
            return "Mini ECU Firmware v0.1";

        case CMD_UNKNOWN:
            return "ERROR: Unknown command";

        case CMD_TOO_LONG:
            return "ERROR: Command too long";

        case CMD_PWM_SET:
            return "OK: PWM updated";

        case CMD_PWM_AUTO:
            return "OK: PWM automatic mode";

        case CMD_PWM_INVALID:
            return "ERROR: PWM duty must be 0 to 100";

        case CMD_NONE:
        default:
            return "";
    }
}
