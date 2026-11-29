#include "SPI.h"
#include "hardware/spi.h"
#include "pico/stdlib.h"

#define SPI_MISO 16
#define SPI_NSS 17
#define SPI_SCK 18
#define SPI_MOSI 19

static bool initialized;

void SPI_Initialise(void)
{
    gpio_init(SPI_NSS);
    gpio_put(SPI_NSS, true);
    gpio_set_dir(SPI_NSS, GPIO_OUT);

    spi_init(spi0, 500000);
    spi_set_format(spi0, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
    gpio_set_function(SPI_MISO, GPIO_FUNC_SPI);
    gpio_set_function(SPI_SCK, GPIO_FUNC_SPI);
    gpio_set_function(SPI_MOSI, GPIO_FUNC_SPI);
    initialized = true;
}

bool SPI_isEnabled(void)
{
    return initialized;
}

bool SPI_write(uint8_t address, uint8_t *data, uint8_t length)
{
    if (!initialized || address > 0x7F || data == NULL || length == 0) {
        return false;
    }

    uint8_t command = address | 0x80;
    gpio_put(SPI_NSS, false);
    bool success = spi_write_blocking(spi0, &command, 1) == 1;
    if (success) {
        success = spi_write_blocking(spi0, data, length) == length;
    }
    gpio_put(SPI_NSS, true);
    return success;
}

bool SPI_read(uint8_t address, uint8_t *dataBuffer, uint8_t length)
{
    if (!initialized || address > 0x7F || dataBuffer == NULL || length == 0) {
        return false;
    }

    uint8_t command = address & 0x7F;
    gpio_put(SPI_NSS, false);
    bool success = spi_write_blocking(spi0, &command, 1) == 1;
    if (success) {
        success = spi_read_blocking(spi0, 0, dataBuffer, length) == length;
    }
    gpio_put(SPI_NSS, true);
    return success;
}
