
#ifndef MINI_ECU_ADC_H
#define MINI_ECU_ADC_H

#include <stdbool.h>
#include <stdint.h>

/* Calibrate ADC1 */
bool adc_init(void);

/* Start ADC transfers using circular DMA */
bool adc_dma_start(void);

/* Read the latest available ADC value */
bool adc_read_raw(uint16_t *value);

/* Check for an ADC/DMA runtime error */
bool adc_dma_has_error(void);

#endif
