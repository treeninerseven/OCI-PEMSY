#include <stdio.h>
#include <stdlib.h>
#include "pico/stdlib.h"
#include "SPI.h"

enum test_mode { OUTPUT, INPUT_PULL, HOLD_LOW };
struct test_pin {
    uint gpio;
    uint physical;
    const char *role;
    enum test_mode mode;
};

// Only drive known board inputs. Unknown header connections get weak pulls.
// LCD RW stays LOW: this board has a 5 V LCD and no safe busy-flag read.
static const struct test_pin pins[] = {
    {0, 1, "LCD contrast", OUTPUT},
    {1, 2, "LCD E", OUTPUT},
    {2, 4, "LCD RW (LOW only)", HOLD_LOW},
    {3, 5, "LCD RS", OUTPUT},
    {4, 6, "LCD D4", OUTPUT},
    {5, 7, "LCD D5", OUTPUT},
    {6, 9, "LCD D6", OUTPUT},
    {7, 10, "LCD D7", OUTPUT},
    {8, 11, "encoder B", INPUT_PULL},
    {9, 12, "encoder A", INPUT_PULL},
    {10, 14, "encoder button", INPUT_PULL},
    {11, 15, "LED1", OUTPUT},
    {12, 16, "header / unknown load", INPUT_PULL},
    {13, 17, "header / unknown load", INPUT_PULL},
    {14, 19, "LED2", OUTPUT},
    {15, 20, "LED3", OUTPUT},
    {16, 21, "radio MISO", INPUT_PULL},
    {17, 22, "radio NSS", OUTPUT},
    {18, 24, "radio SCK", OUTPUT},
    {19, 25, "radio MOSI", OUTPUT},
    {20, 26, "radio DIO0", INPUT_PULL},
    {21, 27, "header / unknown load", INPUT_PULL},
    {22, 29, "header / unknown load", INPUT_PULL},
    {25, 0, "onboard LED (no header pin)", OUTPUT},
    {26, 31, "ADC0 / header", INPUT_PULL},
    {27, 32, "ADC1 / header", INPUT_PULL},
    {28, 34, "ADC2 / header", INPUT_PULL},
};
#define PIN_COUNT (sizeof(pins) / sizeof(pins[0]))

static uint8_t fifo_rx[16];
static bool fifo_write_ok;
static bool fifo_read_ok;

static void report_spi(void)
{
    bool match = fifo_write_ok && fifo_read_ok;
    printf("\nBOOT SPI FIFO (cached; not rerun): write=%s read=%s\n",
           fifo_write_ok ? "OK" : "FAIL", fifo_read_ok ? "OK" : "FAIL");
    printf("Expected:");
    for (uint i = 0; i < 16; ++i) printf(" %02X", i);
    printf("\nActual:  ");
    for (uint i = 0; i < 16; ++i) {
        printf(" %02X", (unsigned)fifo_rx[i]);
        if (fifo_rx[i] != i) match = false;
    }
    printf("\nFIFO: %s\n", match ? "PASS" : "FAIL");
    printf("SPI OK means host transfer completed; FIFO comparison checks data.\n");
}

static void drive(uint pin, bool level)
{
    gpio_put(pin, level);
    gpio_set_dir(pin, GPIO_OUT);
}

static void idle_pins(void)
{
    // Disable LCD reads before touching any data pin. Keep NSS inactive.
    gpio_init(1);
    drive(1, false);
    gpio_init(2);
    drive(2, false);
    gpio_init(17);
    drive(17, true);
    for (uint i = 0; i < PIN_COUNT; ++i) {
        uint pin = pins[i].gpio;
        if (pin == 1 || pin == 2 || pin == 17) continue;
        gpio_init(pin);
        gpio_disable_pulls(pin);
    }
    // Keep clocks/data quiet when GP17 is deliberately held LOW for probing.
    drive(18, false);
    drive(19, false);
}

static void set_phase(uint index, bool high)
{
    const struct test_pin *pin = &pins[index];
    if (pin->mode == OUTPUT) {
        drive(pin->gpio, high);
    } else if (pin->mode == INPUT_PULL) {
        gpio_set_pulls(pin->gpio, high, !high);
    }
    sleep_ms(1);
    printf("\nGP%u physical=%u %s: %s %s, read=%u",
           pin->gpio, pin->physical, pin->role,
           pin->mode == OUTPUT ? "OUTPUT" :
           pin->mode == INPUT_PULL ? "WEAK PULL" : "HOLD",
           pin->mode == HOLD_LOW ? "LOW" : high ? "HIGH" : "LOW",
           (unsigned)gpio_get(pin->gpio));
    if (pin->mode != INPUT_PULL) {
        bool expected = pin->mode == HOLD_LOW ? false : high;
        printf(" [%s]", gpio_get(pin->gpio) == expected ? "MATCH" : "MISMATCH");
    }
    printf("\n");
    printf("Levels GP0..22=");
    for (uint i = 0; i <= 22; ++i) printf("%u", (unsigned)gpio_get(i));
    printf(" GP25..28=");
    for (uint i = 25; i <= 28; ++i) printf("%u", (unsigned)gpio_get(i));
    printf(" (floating inputs may vary; weak pulls are not a PASS/FAIL test)\n");
}

static void help(void)
{
    printf("\nWhole-board GPIO diagnostic: LOW 2s, HIGH 2s, next pin.\n");
    printf("USB commands, then Enter: GPIO number = repeat that pin; a = auto;\n");
    printf("r = cached boot SPI result; h = help. Example: 17 then Enter.\n");
    printf("MISO/DIO0/encoder/unknown loads: INPUT with weak pulls only.\n");
    printf("GP2 stays LOW for LCD safety. GP23/24/29 are Pico internal and untouched.\n");
    printf("LCD content is not maintained during GPIO tests. Measure against GND.\n");
}

int main(void)
{
    stdio_init_all();
    idle_pins();
    sleep_ms(100); // Give the radio time to power up; no TX or RX mode changes.
    uint8_t tx[16];
    for (uint i = 0; i < 16; ++i) tx[i] = (uint8_t)i;
    SPI_Initialise();
    fifo_write_ok = SPI_write(0, tx, sizeof(tx));
    fifo_read_ok = SPI_read(0, fifo_rx, sizeof(fifo_rx));
    idle_pins();

    // No indefinite wait for a USB terminal: standalone probing must work too.
    for (uint i = 0; i < 50 && !stdio_usb_connected(); ++i) sleep_ms(100);
    help();
    report_spi();

    uint index = 0;
    bool high = false;
    bool automatic = true;
    bool usb_connected = stdio_usb_connected();
    char command[12];
    uint used = 0;
    bool overflow = false;
    set_phase(index, high);
    absolute_time_t deadline = make_timeout_time_ms(2000);

    while (true) {
        bool connected = stdio_usb_connected();
        if (connected && !usb_connected) {
            help();
            report_spi();
            set_phase(index, high);
        }
        usb_connected = connected;
        int c = getchar_timeout_us(0);
        if (c == '\r' || c == '\n') {
            if (used && !overflow) {
                command[used] = '\0';
                if (command[0] == 'r') report_spi();
                else if (command[0] == 'h') help();
                else {
                    bool found = false;
                    if (command[0] == 'a' && used == 1) {
                        automatic = true;
                        index = 0;
                        found = true;
                    } else {
                        char *end;
                        long requested = strtol(command, &end, 10);
                        if (end != command && *end == '\0') {
                            for (uint i = 0; i < PIN_COUNT; ++i) {
                                if (requested == (long)pins[i].gpio) {
                                    index = i;
                                    automatic = false;
                                    found = true;
                                    break;
                                }
                            }
                        }
                    }
                    if (found) {
                        idle_pins();
                        high = false;
                        set_phase(index, high);
                        deadline = make_timeout_time_ms(2000);
                    } else printf("Unknown command or excluded GPIO. Use h.\n");
                }
            } else if (overflow) printf("Command too long; ignored.\n");
            used = 0;
            overflow = false;
        } else if (c >= 32 && c <= 126) {
            if (used + 1 < sizeof(command)) command[used++] = (char)c;
            else overflow = true;
        }

        if (time_reached(deadline)) {
            if (high && automatic) {
                idle_pins();
                index = (index + 1) % PIN_COUNT;
                if (index == 0) { help(); report_spi(); }
            }
            high = !high;
            set_phase(index, high);
            deadline = make_timeout_time_ms(2000);
        }
        sleep_ms(1);
    }
}
