
#ifndef MINI_ECU_ADXL345_H
#define MINI_ECU_ADXL345_H

#include <stdbool.h>
#include <stdint.h>

/* Raw acceleration measurements */
typedef struct
{
    int16_t x;
    int16_t y;
    int16_t z;
} adxl345_axes_t;

/* Read one sensor register */
bool ADXL345_ReadRegister(uint8_t address,
                          uint8_t *value);

/* Write one sensor register */
bool ADXL345_WriteRegister(uint8_t address,
                           uint8_t value);

/* Configure and enable measurements */
bool ADXL345_Init(void);

/* Read X, Y and Z acceleration */
bool ADXL345_ReadXYZ(adxl345_axes_t *axes);

#endif
