
#ifndef MINI_ECU_MOTOR_CONTROL_H
#define MINI_ECU_MOTOR_CONTROL_H

#include <stdbool.h>
#include <stdint.h>

/* Initialize the motor-control state. */
void MotorControl_Init(uint32_t now_ms);

/* Set the requested PWM duty for motor control. */
bool MotorControl_SetTarget(uint8_t duty_percent);

/* Update the applied duty using a gradual ramp. */
void MotorControl_Process(uint32_t now_ms);

/* Read the requested and applied duty cycles. */
uint8_t MotorControl_GetTarget(void);
uint8_t MotorControl_GetAppliedDuty(void);

/* Immediately reset the motor command to zero. */
void MotorControl_Stop(void);

#endif
