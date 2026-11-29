#include "app/sensor.h"
#include "hal/adc.h"

#include <stddef.h>

/* Private sensor data */
static uint16_t s_adc_raw = 0U;
static bool s_adc_valid = false;

/* Initialize sensor state */
void Sensor_Init(void)
{
    s_adc_raw = 0U;
    s_adc_valid = false;
}

/* Read the potentiometer */
void Sensor_Sample(void)
{
    uint16_t value = 0U;

    if (adc_read_raw(&value))
    {
        s_adc_raw = value;
        s_adc_valid = true;
    }
    else
    {
        s_adc_valid = false;
    }
}

/* Get the last ADC measurement */
bool Sensor_GetRaw(uint16_t *value)
{
    if ((value == NULL) || !s_adc_valid)
    {
        return false;
    }

    *value = s_adc_raw;
    return true;
}
