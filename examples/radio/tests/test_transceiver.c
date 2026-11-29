#include <assert.h>
#include "transceiver.h"
static void (*handler)(void);
static uint8_t mode = STANDBY;
static bool init_ok = true;
static uint32_t irq_events;
static bool interrupts_disabled;
static bool dio_high;
static int sequence;
void sleep_ms(uint32_t ms) { assert(ms == 5); }
void RFM_StandbyMode(void) { mode = STANDBY; sequence = 1; }
void RFM_Send(uint8_t recipient, const char *message) {
    assert(sequence == 1 && mode == STANDBY && recipient == 2 && message[0] == 'H');
    sequence = 2;
}
void RFM_TxMode(void) { assert(sequence == 2); mode = TX; }
bool gpio_get(unsigned p) { assert(p == 20); return dio_high; }
bool RFM_Initialize(int8_t power, uint8_t node) {
    assert(power == -8 && node == 1); return init_ok;
}
uint8_t RFM_GetMode(void) { return mode; }
void RFM_RxMode(void) { mode = RX; }
void gpio_init(unsigned p) { assert(p == 20); }
void gpio_set_dir(unsigned p, bool out) { assert(p == 20 && !out); }
void gpio_disable_pulls(unsigned p) { assert(p == 20); }
uint32_t gpio_get_irq_event_mask(unsigned p) { assert(p == 20); return irq_events; }
void gpio_acknowledge_irq(unsigned p, uint32_t e) { assert(p == 20); irq_events &= ~e; }
void gpio_add_raw_irq_handler(unsigned p, void (*h)(void)) { assert(p == 20); handler = h; }
void gpio_set_irq_enabled(unsigned p, uint32_t e, bool on) { assert(p == 20 && e == 8); (void)on; }
void irq_set_enabled(unsigned i, bool on) { assert(i == IO_IRQ_BANK0 && on); }
uint32_t save_and_disable_interrupts(void) { assert(!interrupts_disabled); interrupts_disabled = true; return 42; }
void restore_interrupts(uint32_t s) { assert(interrupts_disabled && s == 42); interrupts_disabled = false; }
static void edge(uint8_t m) { mode = m; irq_events = 8; handler(); assert(irq_events == 0); }
int main(void) {
    assert(!transceiver_init(0)); assert(!transceiver_init(255));
    init_ok = false; assert(!transceiver_init(1)); assert(handler == 0);
    init_ok = true; assert(transceiver_init(1)); assert(mode == RX);
    assert(transceiver_take_events() == 0);
    edge(RX); assert(transceiver_take_events() == TRANSCEIVER_RECEIVED);
    assert(transceiver_take_events() == 0);
    edge(TX); assert(transceiver_take_events() == TRANSCEIVER_SENT);
    edge(STANDBY); assert(transceiver_take_events() == 0);
    edge(RX); edge(TX); assert(transceiver_take_events() == (TRANSCEIVER_SENT | TRANSCEIVER_RECEIVED));
    irq_events = 0; handler(); assert(transceiver_take_events() == 0);
    mode = RX;
    assert(!transceiver_send(2, 0)); assert(!transceiver_send(0, "Hallo"));
    assert(!transceiver_send(2, "")); assert(!transceiver_send(2, "12345678901234567"));
    dio_high = true; assert(!transceiver_send(2, "Hallo")); dio_high = false;
    edge(RX); assert(!transceiver_send(2, "Hallo"));
    assert(transceiver_take_events() == TRANSCEIVER_RECEIVED);
    assert(transceiver_send(2, "Hallo")); assert(mode == TX);
    assert(!transceiver_send(2, "Hallo"));
    edge(TX); assert(transceiver_take_events() == TRANSCEIVER_SENT);
    transceiver_finish_send(); assert(mode == RX);
    return 0;
}
