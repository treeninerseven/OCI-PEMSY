#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "SPI.h"
#include "lcd.h"
#include "led.h"

int main(void)
{
    stdio_init_all();
    led_init();
    lcd_init();
    SPI_Initialise();

    // Start with a fully power-cycled board: the radio must be in standby
    // with an empty FIFO. Resetting only the Pico does not clear the radio.
    uint8_t sent[] = "SPI FIFO TEST OK";
    uint8_t received[16] = {0};
    bool success = SPI_write(0, sent, sizeof(received)) &&
                   SPI_read(0, received, sizeof(received)) &&
                   memcmp(sent, received, sizeof(received)) == 0;

    lcd_writeCommand(0x0C);
    lcd_locate(0, 0);
    lcd_print("Radio SPI test");
    lcd_locate(1, 0);
    if (success) {
        led_green(LED1);
        lcd_print("FIFO: PASS");
    } else {
        led_red(LED1);
        lcd_print("FIFO: FAIL");
    }

    // Repeat only the result so USB monitors can connect after startup.
    // Do not rerun the FIFO transaction without restarting the test.
    while (true) {
        printf("Radio SPI FIFO: %s\n", success ? "PASS" : "FAIL");
        sleep_ms(2000);
    }
}
