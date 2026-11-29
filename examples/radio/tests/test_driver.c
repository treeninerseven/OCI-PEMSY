#include <assert.h>
#include <string.h>
#include "rfm69c.h"

static uint8_t registers[128];
static uint8_t fifo[128];
static unsigned read_position, write_position;
static bool enabled, fail_read, fail_write;

void SPI_Initialise(void) { enabled = true; }
bool SPI_isEnabled(void) { return enabled; }
void sleep_ms(uint32_t ms) { (void)ms; }

bool SPI_write(uint8_t address, uint8_t *data, uint8_t length)
{
    if (fail_write) return false;
    if (address == 0) {
        assert(write_position + length <= sizeof(fifo));
        memcpy(fifo + write_position, data, length);
        write_position += length;
    } else {
        assert(address + length <= sizeof(registers));
        memcpy(registers + address, data, length);
    }
    return true;
}

bool SPI_read(uint8_t address, uint8_t *data, uint8_t length)
{
    if (fail_read) return false;
    if (address == 0) {
        assert(read_position + length <= write_position);
        memcpy(data, fifo + read_position, length);
        read_position += length;
    } else if (address == 0x27) {
        assert(length == 1);
        data[0] = 0xE0; // ModeReady, RxReady, TxReady.
    } else if (address == 0x1E) {
        assert(length == 1);
        data[0] = 0x10; // AFC complete.
    } else {
        memcpy(data, registers + address, length);
    }
    return true;
}

int main(void)
{
    fail_write = true;
    assert(!RFM_Initialize(-8, 1));
    fail_write = false;
    fail_read = true;
    assert(!RFM_Initialize(-8, 1));
    fail_read = false;
    read_position = write_position = 0;
    assert(RFM_Initialize(-8, 1));
    assert(RFM_GetMode() == STANDBY && RFM_GetNodeAddress() == 1);
    assert(registers[0x11] == (0x80 | 10)); // -8 dBm, PA0 enabled.
    uint32_t frequency = (869840000ULL * 524288ULL) / 32000000ULL;
    assert(registers[7] == (uint8_t)(frequency >> 16));
    assert(registers[8] == (uint8_t)(frequency >> 8));
    assert(registers[9] == (uint8_t)frequency);

    read_position = write_position = 0;
    RFM_Send(2, "Hi");
    assert(write_position == 18 && fifo[0] == 2 && fifo[1] == 1);
    assert(fifo[2] == 'H' && fifo[3] == 'i');
    for (unsigned i = 4; i < 18; i++) assert(fifo[i] == 0);
    read_position = write_position = 0;
    RFM_Send(255, "ABCDEFGHIJKLMNOP");
    assert(write_position == 18 && fifo[17] == 'P');

    // Feed a complete incoming broadcast with no NUL in its 16 text bytes.
    fifo[0] = 255;
    fifo[1] = 2;
    Packet packet = RFM_GetRxPacket();
    assert(packet.sender == 2 && packet.isBroadcast);
    assert(strcmp(packet.messageText, "ABCDEFGHIJKLMNOP") == 0);
    assert(packet.messageText[16] == '\0' && read_position == 18);
    read_position = 0;
    fifo[0] = 1;
    packet = RFM_GetRxPacket();
    assert(!packet.isBroadcast && packet.sender == 2);
    return 0;
}
