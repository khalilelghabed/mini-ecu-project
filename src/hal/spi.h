#ifndef MINI_ECU_SPI_H
#define MINI_ECU_SPI_H

#include <stdbool.h>
#include <stdint.h>

void spi_cs_select(void);
void spi_cs_release(void);

bool spi_transfer(uint8_t *tx,
                  uint8_t *rx,
                  uint16_t size);

#endif
