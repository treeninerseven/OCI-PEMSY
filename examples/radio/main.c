#include <stdio.h>
#include <string.h>
#include "transceiver.h"
#include "encoder.h"
#include "lcd.h"
#include "led.h"

#define COURSE_NODE_ADDRESS 1  // Local address
#define COURSE_RECIPIENT    2  // Destination address

static void display_line(uint8_t row, const char *text)
{
    char line[17];
    size_t length = strlen(text);
    if (length > 16) length = 16;
    memset(line, ' ', 16);
    memcpy(line, text, length);
    line[16] = '\0';
    lcd_locate(row, 0);
    lcd_print(line);
}

int main(void)
{
    stdio_init_all();
    led_init();
    lcd_init();
    lcd_writeCommand(0x0C);
    display_line(0, "Starting radio");
    if (!transceiver_init(COURSE_NODE_ADDRESS)) {
        display_line(1, "SPI init failed");
        led_red(LED1);
        while (true) { sleep_ms(1000); }
    }
    encoder_init();

    bool editing = false;
    bool send_pending = false;
    bool sending = false;
    bool have_received = false;
    bool dirty = true;
    Packet received = {0};
    char message[17] = {0};
    unsigned length = 0;
    char letter = 'A';
    int previous_rotation = rotation;
    int previous_short = short_press_count;
    int previous_long = long_press_count;

    while (true) {
        uint32_t events = transceiver_take_events();
        if (events & TRANSCEIVER_RECEIVED) {
            received = RFM_GetRxPacket();
            have_received = true;
            dirty = true;
            led_toggle(LED2);
            printf("From %u: %s\n", received.sender, received.messageText);
        }
        if (events & TRANSCEIVER_SENT) {
            transceiver_finish_send();
            sending = false;
            dirty = true;
            led_toggle(LED1);
            printf("Sent; listening in RX\n");
        }

        int current_rotation = rotation;
        int current_short = short_press_count;
        int current_long = long_press_count;
        int steps = current_rotation - previous_rotation;
        int presses = current_short - previous_short;
        bool long_press = current_long != previous_long;
        previous_rotation = current_rotation;
        previous_short = current_short;
        previous_long = current_long;

        if (editing) {
            if (length < 16) {
                while (steps > 0) {
                    letter = letter == 'Z' ? 'A' : letter + 1;
                    steps--;
                    dirty = true;
                }
                while (steps < 0) {
                    letter = letter == 'A' ? 'Z' : letter - 1;
                    steps++;
                    dirty = true;
                }
                while (presses > 0 && length < 16) {
                    message[length++] = letter;
                    message[length] = '\0';
                    letter = 'A';
                    presses--;
                    dirty = true;
                }
            }
            if (long_press) {
                editing = false;
                send_pending = length != 0;
                dirty = true;
            }
        } else if (long_press && !sending && !send_pending) {
            editing = true;
            length = 0;
            message[0] = '\0';
            letter = 'A';
            dirty = true;
        }

        if (send_pending && transceiver_send(COURSE_RECIPIENT, message)) {
            send_pending = false;
            sending = true;
            dirty = true;
        }

        if (dirty) {
            char title[17];
            if (editing) {
                snprintf(title, sizeof(title), "Write to %u", COURSE_RECIPIENT);
                display_line(0, title);
                char preview[17];
                memcpy(preview, message, length);
                if (length < 16) {
                    preview[length] = letter;
                    preview[length + 1] = '\0';
                } else {
                    preview[16] = '\0';
                }
                display_line(1, preview);
            } else if (sending || send_pending) {
                display_line(0, sending ? "Sending..." : "Waiting to send");
                display_line(1, message);
            } else if (have_received) {
                snprintf(title, sizeof(title), "From %u%s", received.sender,
                         received.isBroadcast ? " (all)" : "");
                display_line(0, title);
                display_line(1, received.messageText);
            } else {
                snprintf(title, sizeof(title), "Node %u: RX", COURSE_NODE_ADDRESS);
                display_line(0, title);
                display_line(1, "Hold 3s to write");
            }
            dirty = false;
        }
        sleep_ms(5);
    }
}
