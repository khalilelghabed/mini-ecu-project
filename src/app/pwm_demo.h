
#ifndef MINI_ECU_PWM_DEMO_H
#define MINI_ECU_PWM_DEMO_H

#include <stdbool.h>
#include <stdint.h>

/* Initialize the PWM demonstration. */
bool PwmDemo_Init(uint32_t now_ms);

/* Update the automatic brightness sequence. */
void PwmDemo_Process(uint32_t now_ms);

/* Switch to manual PWM control. */
bool PwmDemo_SetManualDuty(uint8_t duty_percent);

/* Restart the automatic brightness sequence. */
bool PwmDemo_SetAuto(uint32_t now_ms);

#endif
