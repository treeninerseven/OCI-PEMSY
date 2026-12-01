#include "pico/stdlib.h"

#define NSS_PIN 17

int main(void)
{
    bool level = true;
    gpio_init(NSS_PIN);
    gpio_put(NSS_PIN, level);
    gpio_set_dir(NSS_PIN, GPIO_OUT);

    while (true) {
        sleep_ms(2000);
        level = !level;
        gpio_put(NSS_PIN, level);
    }
}
