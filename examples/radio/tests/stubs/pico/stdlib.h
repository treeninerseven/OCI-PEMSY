#pragma once
#include <stdbool.h>
#include <stdint.h>
#define GPIO_IN 0
#define GPIO_IRQ_EDGE_RISE 8u
#define IO_IRQ_BANK0 13
void sleep_ms(uint32_t ms);
void stdio_init_all(void);
void gpio_init(unsigned pin);
void gpio_set_dir(unsigned pin, bool out);
void gpio_disable_pulls(unsigned pin);
uint32_t gpio_get_irq_event_mask(unsigned pin);
void gpio_acknowledge_irq(unsigned pin, uint32_t events);
void gpio_add_raw_irq_handler(unsigned pin, void (*handler)(void));
void gpio_set_irq_enabled(unsigned pin, uint32_t events, bool enabled);
void irq_set_enabled(unsigned irq, bool enabled);
bool gpio_get(unsigned pin);
