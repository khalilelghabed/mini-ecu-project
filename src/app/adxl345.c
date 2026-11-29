
#include "app/adxl345.h"
#include "hal/spi.h"

#include <stddef.h>

/* ADXL345 register addresses */
#define ADXL345_REG_DEVID         0x00U
#define ADXL345_REG_POWER_CTL     0x2DU
#define ADXL345_REG_DATA_FORMAT   0x31U
#define ADXL345_REG_DATAX0        0x32U

/* SPI command flags */
#define ADXL345_SPI_READ          0x80U
#define ADXL345_SPI_MULTIBYTE     0x40U

/* Configuration values */
#define ADXL345_EXPECTED_ID       0xE5U
#define ADXL345_MEASURE_ENABLE    0x08U
#define ADXL345_FULL_RES_2G       0x08U

/* Write a value into one register */
bool ADXL345_WriteRegister(uint8_t address,
                           uint8_t value)
{
    uint8_t tx[2] = {address, value};
    uint8_t rx[2] = {0U, 0U};

    spi_cs_select();

    bool success = spi_transfer(tx, rx, 2U);

    spi_cs_release();

    return success;
}

/* Read the value of one register */
bool ADXL345_ReadRegister(uint8_t address,
                          uint8_t *value)
{
    if (value == NULL)
    {
        return false;
    }

    uint8_t tx[2] =
    {
        (uint8_t)(ADXL345_SPI_READ | address),
        0x00U
    };

    uint8_t rx[2] = {0U, 0U};

    spi_cs_select();

    bool success = spi_transfer(tx, rx, 2U);

    spi_cs_release();

    if (!success)
    {
        return false;
    }

    *value = rx[1];

    return true;
}

/* Initialize the accelerometer */
bool ADXL345_Init(void)
{
    uint8_t value = 0U;

    /* Step 1: Verify the device ID */
    if (!ADXL345_ReadRegister(
            ADXL345_REG_DEVID, &value))
    {
        return false;
    }

    if (value != ADXL345_EXPECTED_ID)
    {
        return false;
    }

    /* Step 2: Full resolution, +/-2g */
    if (!ADXL345_WriteRegister(
            ADXL345_REG_DATA_FORMAT,
            ADXL345_FULL_RES_2G))
    {
        return false;
    }

    /* Verify DATA_FORMAT */
    if (!ADXL345_ReadRegister(
            ADXL345_REG_DATA_FORMAT, &value))
    {
        return false;
    }

    if (value != ADXL345_FULL_RES_2G)
    {
        return false;
    }

    /* Step 3: Enable measurement mode */
    if (!ADXL345_WriteRegister(
            ADXL345_REG_POWER_CTL,
            ADXL345_MEASURE_ENABLE))
    {
        return false;
    }

    /* Step 4: Verify POWER_CTL */
    if (!ADXL345_ReadRegister(
            ADXL345_REG_POWER_CTL, &value))
    {
        return false;
    }

    return (value == ADXL345_MEASURE_ENABLE);
}

/* Combine low and high bytes into signed data */
static int16_t ADXL345_JoinBytes(uint8_t low,
                                 uint8_t high)
{
    uint16_t raw =
        (uint16_t)low |
        ((uint16_t)high << 8U);

    /* Convert 16-bit two's complement */
    if (raw >= 0x8000U)
    {
        return (int16_t)((int32_t)raw - 65536L);
    }

    return (int16_t)raw;
}

/* Read acceleration on the three axes */
bool ADXL345_ReadXYZ(adxl345_axes_t *axes)
{
    if (axes == NULL)
    {
        return false;
    }

    /* Read + multibyte + DATAX0 address */
    uint8_t tx[7] =
    {
        (uint8_t)(
            ADXL345_SPI_READ |
            ADXL345_SPI_MULTIBYTE |
            ADXL345_REG_DATAX0
        ),
        0U, 0U, 0U, 0U, 0U, 0U
    };

    uint8_t rx[7] = {0U};

    spi_cs_select();

    bool success = spi_transfer(tx, rx, 7U);

    spi_cs_release();

    if (!success)
    {
        return false;
    }

    /* rx[0] is not measurement data */
    axes->x = ADXL345_JoinBytes(rx[1], rx[2]);
    axes->y = ADXL345_JoinBytes(rx[3], rx[4]);
    axes->z = ADXL345_JoinBytes(rx[5], rx[6]);

    return true;
}
