#ifndef MINI_ECU_ADC_H
#define MINI_ECU_ADC_H

#include <stdbool.h>
#include <stdint.h>

bool adc_init(void);
bool adc_read_raw(uint16_t *value);

#endif
