#include <assert.h>
#include <setjmp.h>
#include <string.h>

// Run the firmware loop with scripted inputs and no hardware side effects.
#define main messenger_firmware_main
#include "../main.c"
#undef main

volatile int rotation;
volatile int short_press_count;
volatile int long_press_count;
static jmp_buf finished;
static unsigned step, send_calls, completions;
static uint32_t next_events;
static uint8_t display_row;
static char display[2][17];

void stdio_init_all(void) {}
void led_init(void) {}
void led_red(uint8_t pin) { (void)pin; assert(false); }
void led_toggle(uint8_t pin) { (void)pin; }
void lcd_init(void) {}
void lcd_writeCommand(char command) { (void)command; }
void lcd_locate(uint8_t row, uint8_t col) { assert(row < 2 && col == 0); display_row = row; }
void lcd_print(char *text) {
    assert(strlen(text) == 16);
    memcpy(display[display_row], text, 17);
}
void encoder_init(void) {}
bool transceiver_init(uint8_t node) { assert(node == COURSE_NODE_ADDRESS); return true; }
uint32_t transceiver_take_events(void) {
    uint32_t events = next_events;
    next_events = 0;
    return events;
}
Packet RFM_GetRxPacket(void) {
    Packet packet = {.sender = 2, .messageText = "RX DURING EDIT"};
    return packet;
}
bool transceiver_send(uint8_t recipient, const char *message) {
    assert(recipient == COURSE_RECIPIENT);
    send_calls++;
    if (send_calls <= 2) {
        assert(strcmp(message, "B") == 0);
        return send_calls == 2; // First attempt deferred for incoming traffic.
    }
    assert(send_calls == 3 && strcmp(message, "AAAAAAAAAAAAAAAA") == 0);
    return true;
}
void transceiver_finish_send(void) { completions++; }

void sleep_ms(uint32_t ms) {
    assert(ms == 5);
    switch (++step) {
    case 1: long_press_count++; break; // Enter editing.
    case 2: rotation++; break;         // Select B.
    case 3: short_press_count++; break;
    case 4: next_events = TRANSCEIVER_RECEIVED; break;
    case 5:
        assert(strncmp(display[0], "Write to", 8) == 0);
        long_press_count++;
        break;
    case 7: next_events = TRANSCEIVER_SENT; break;
    case 8:
        assert(strncmp(display[1], "RX DURING EDIT", 14) == 0);
        long_press_count++;
        break;
    case 9: short_press_count += 20; break; // Cap at 16, ignore excess.
    case 10: rotation++; break;             // Full buffer stays unchanged.
    case 11: long_press_count++; break;
    case 12: next_events = TRANSCEIVER_SENT; break;
    case 13: long_press_count++; break;
    case 14: long_press_count++; break; // Cancel empty edit.
    case 15:
        assert(send_calls == 3 && completions == 2);
        assert(strncmp(display[1], "RX DURING EDIT", 14) == 0);
        longjmp(finished, 1);
    }
}

int main(void) {
    if (setjmp(finished) == 0) messenger_firmware_main();
    return 0;
}
