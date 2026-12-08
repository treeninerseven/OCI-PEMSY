#include <stdio.h>
#include "transceiver.h"
#include "lcd.h"
#include "led.h"

#define COURSE_NODE_ADDRESS 1  // Local address

int main(void)
{
    stdio_init_all();
    led_init();
    lcd_init();
    lcd_writeCommand(0x0C);
    lcd_print("Waiting for data");
    if (!transceiver_init(COURSE_NODE_ADDRESS)) {
        lcd_locate(1, 0);
        lcd_print("SPI init failed");
        led_red(LED1);
        while (true) { sleep_ms(1000); }
    }

    while (true) {
        uint32_t events = transceiver_take_events();
        if (events & TRANSCEIVER_RECEIVED) {
            Packet packet = RFM_GetRxPacket();
            char line[17];
            snprintf(line, sizeof(line), "From: %3u %s   ",
                     packet.sender, packet.isBroadcast ? "ALL" : "   ");
            lcd_locate(0, 0);
            lcd_print(line);
            snprintf(line, sizeof(line), "%-16s", packet.messageText);
            lcd_locate(1, 0);
            lcd_print(line);
            led_toggle(LED1);
            printf("From %u%s: %s\n", packet.sender,
                   packet.isBroadcast ? " (broadcast)" : "", packet.messageText);
        }
        sleep_ms(5);
    }
}
