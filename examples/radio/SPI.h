#ifndef COURSE_SPI_H
#define COURSE_SPI_H

#include <stdbool.h>
#include <stdint.h>

void SPI_Initialise(void);
bool SPI_isEnabled(void);
bool SPI_write(uint8_t address, uint8_t *data, uint8_t length);
bool SPI_read(uint8_t address, uint8_t *dataBuffer, uint8_t length);

#endif
