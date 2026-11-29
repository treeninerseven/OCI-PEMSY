#ifndef COURSE_TRANSCEIVER_H
#define COURSE_TRANSCEIVER_H

#include "rfm69c.h"

#define TRANSCEIVER_SENT 1u
#define TRANSCEIVER_RECEIVED 2u

bool transceiver_init(uint8_t node_address);
// Atomically take pending events; call from the main loop.
uint32_t transceiver_take_events(void);
bool transceiver_send(uint8_t recipient, const char *message);
void transceiver_finish_send(void);

#endif
