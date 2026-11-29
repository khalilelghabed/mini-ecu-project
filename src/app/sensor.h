#ifndef MINI_ECU_SENSOR_H
#define MINI_ECU_SENSOR_H

#include <stdbool.h>
#include <stdint.h>

void Sensor_Init(void);
void Sensor_Sample(void);
bool Sensor_GetRaw(uint16_t *value);

#endif
