
#ifndef MINI_ECU_PWM_H
#define MINI_ECU_PWM_H

#include <stdint.h>
#include <stdbool.h>

void pwm_init(void);

bool pwm_start(void);

bool pwm_set_duty_percent(uint8_t duty_percent);

uint8_t pwm_get_duty_percent(void);

void pwm_stop(void);

#endif
