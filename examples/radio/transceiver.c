#include "transceiver.h"
#include "hardware/sync.h"

#define RADIO_DIO0 20

static volatile uint32_t pending_events;

static void radio_irq(void)
{
    uint32_t events = gpio_get_irq_event_mask(RADIO_DIO0);
    if (events & GPIO_IRQ_EDGE_RISE) {
        gpio_acknowledge_irq(RADIO_DIO0, GPIO_IRQ_EDGE_RISE);
        // RFM_GetMode reads a software variable; never access SPI in this ISR.
        uint8_t mode = RFM_GetMode();
        if (mode == TX) {
            pending_events |= TRANSCEIVER_SENT;
        } else if (mode == RX) {
            pending_events |= TRANSCEIVER_RECEIVED;
        }
    }
}

bool transceiver_init(uint8_t node_address)
{
    if (node_address == 0 || node_address == 0xFF ||
        !RFM_Initialize(-8, node_address)) {
        return false;
    }

    gpio_init(RADIO_DIO0);
    gpio_set_dir(RADIO_DIO0, GPIO_IN);
    gpio_disable_pulls(RADIO_DIO0);
    pending_events = 0;
    // A raw handler claims only GP20, leaving the encoder's SDK callback intact.
    gpio_add_raw_irq_handler(RADIO_DIO0, radio_irq);
    gpio_acknowledge_irq(RADIO_DIO0, GPIO_IRQ_EDGE_RISE);
    gpio_set_irq_enabled(RADIO_DIO0, GPIO_IRQ_EDGE_RISE, true);
    irq_set_enabled(IO_IRQ_BANK0, true);
    RFM_RxMode();
    return true;
}

uint32_t transceiver_take_events(void)
{
    uint32_t saved = save_and_disable_interrupts();
    uint32_t events = pending_events;
    pending_events = 0;
    restore_interrupts(saved);
    return events;
}

bool transceiver_send(uint8_t recipient, const char *message)
{
    if (message == NULL || recipient == 0 || RFM_GetMode() != RX) {
        return false;
    }
    uint32_t length = 0;
    while (length <= 16 && message[length] != '\0') {
        length++;
    }
    if (length == 0 || length > 16) {
        return false;
    }

    uint32_t saved = save_and_disable_interrupts();
    // Give a received packet priority instead of overwriting its FIFO.
    if (pending_events != 0 || gpio_get(RADIO_DIO0)) {
        restore_interrupts(saved);
        return false;
    }
    gpio_set_irq_enabled(RADIO_DIO0, GPIO_IRQ_EDGE_RISE, false);
    restore_interrupts(saved);

    RFM_StandbyMode();
    sleep_ms(5);
    RFM_Send(recipient, message);
    gpio_acknowledge_irq(RADIO_DIO0, GPIO_IRQ_EDGE_RISE);
    RFM_TxMode();
    // Enable after currentMode is TX; a latched edge is still delivered.
    gpio_set_irq_enabled(RADIO_DIO0, GPIO_IRQ_EDGE_RISE, true);
    return true;
}

void transceiver_finish_send(void)
{
    if (RFM_GetMode() != TX) {
        return;
    }
    gpio_set_irq_enabled(RADIO_DIO0, GPIO_IRQ_EDGE_RISE, false);
    RFM_StandbyMode();
    sleep_ms(5);
    gpio_acknowledge_irq(RADIO_DIO0, GPIO_IRQ_EDGE_RISE);
    RFM_RxMode();
    gpio_set_irq_enabled(RADIO_DIO0, GPIO_IRQ_EDGE_RISE, true);
}
