#include <stdio.h>
#include "transceiver.h"
#include "lcd.h"
#include "led.h"

#define COURSE_NODE_ADDRESS 1  // Local address
#define COURSE_RECIPIENT    2  // Destination address

int main(void)
{
    stdio_init_all();
    led_init();
    lcd_init();
    lcd_writeCommand(0x0C);
    lcd_print("Radio TX test");
    if (!transceiver_init(COURSE_NODE_ADDRESS)) {
        lcd_locate(1, 0);
        lcd_print("SPI init failed");
        led_red(LED1);
        while (true) { sleep_ms(1000); }
    }

    uint32_t last_send = to_ms_since_boot(get_absolute_time());
    while (true) {
        uint32_t events = transceiver_take_events();
        if (events & TRANSCEIVER_SENT) {
            transceiver_finish_send();
            led_toggle(LED1);
            lcd_locate(1, 0);
            lcd_print("Packet sent     ");
            printf("Packet sent; returned to RX\n");
        }
        if (events & TRANSCEIVER_RECEIVED) {
            (void)RFM_GetRxPacket();
        }
        uint32_t now = to_ms_since_boot(get_absolute_time());
        if (now - last_send >= 3000 &&
            transceiver_send(COURSE_RECIPIENT, "Hallo")) {
            last_send = now;
        }
        sleep_ms(5);
    }
}
