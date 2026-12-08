# Chapter 10: Radio operation

## Whole-board diagnostic

`board_gpio_diagnostic.uf2` prints the actual boot-time SPI FIFO data and scans
all exposed Pico GPIO plus the onboard LED, with two seconds per LOW/HIGH phase.
USB commands can hold the scan on one selected GPIO. Peripheral outputs and
switch contacts remain inputs; LCD RW stays LOW. See
[GPIO_DIAGNOSTIC.md](GPIO_DIAGNOSTIC.md) for pin coverage, restrictions and use.

## Standalone NSS toggle

`nss_toggle.c` drives NSS on GP17 (Pico physical pin 22) as a GPIO output.
It starts HIGH, waits two seconds, then alternates LOW/HIGH every two seconds
(four-second period). It only initializes GP17; SPI, radio, LCD and stdio are unused.

After configuring the build as shown below:

```sh
cmake --build build-radio --target radio_nss_toggle -j2
```

Flash `build-radio/radio_nss_toggle.uf2` via BOOTSEL / `RPI-RP2`.

## Step 1: SPI interface (10.11–10.12)

`SPI.c` provides the four interfaces required by the handout. It uses SPI0 at
500 kHz, 8-bit mode 0, MSB first. MISO is GP16, NSS GP17, SCK GP18 and MOSI
GP19. NSS is controlled as a GPIO and remains low throughout each address and
data transfer. Address 0 selects the radio FIFO; other addresses select registers.
Calls return false before initialization, for invalid arguments, or for incomplete
transfers. Calls must be serialized; do not access SPI concurrently from an ISR.

Build from the repository root:

```sh
export PATH="$PWD/.deps/python/cmake/data/bin:$PWD/.deps/arm-gnu-toolchain-14.2.rel1-aarch64-arm-none-eabi/bin:$PATH"
cmake -S examples/radio -B build-radio -DPICO_SDK_PATH="$PWD/.deps/pico-sdk"
cmake --build build-radio --target course_spi -j2
```

## Step 2: Standalone FIFO check (10.12)

`spi_test.c` calls the supplied course `testSPI()`. It writes 16 known bytes to
FIFO address 0, reads them back, and compares all 16 bytes. It does not configure or start radio transmission.

```sh
cmake --build build-radio --target radio_spi_test -j2
```

Flash `build-radio/radio_spi_test.uf2`, then **disconnect and reconnect board
power**. This ensures the RFM69W starts in standby with an empty FIFO. Pico reset
alone does not reset the radio. The transaction runs once per boot; the LCD and
LED1 show PASS/green or FAIL/red. The existing LED driver assumes HIGH is green;
confirm the actual LED polarity on your board. USB CDC repeats the result every
two seconds. A passing FIFO check verifies the local SPI connection only.

## Step 3: Supplied driver integration (10.13–10.14.1)

`rfm69c.c/.h` are the supplied course files. Local adjustments correct the SPI
initialization spelling, propagate FIFO test failure, clear short-message padding,
correct a signed-byte pointer mismatch,
and mark the mode shared with the ISR as volatile. The driver retains its original
blocking mode-change waits; if the radio does not respond, those waits may block.

Set the frequency directly in [`rfm69c.c`](rfm69c.c):

```c
#define COURSE_FREQUENCY_HZ 869860000ULL
```

This selects group 4 (869.86 MHz). Groups 1–6 use 869.80, 869.82,
869.84, 869.86, 869.88 and 869.90 MHz. Enter the frequency in Hz,
then rebuild each board. Both boards must use the same frequency.
CMake does not select or override the frequency.

The supplied `RFM_Initialize()` accepts power directly in dBm and adds 18
internally. Pass `-8` for the handout's initial -8 dBm setting, not `10`.

## Step 4: Completion interrupts (10.14.2)

`transceiver_init()` initializes the radio at -8 dBm, attaches a rising-edge
handler to DIO0/GP20, and enters RX. Its raw GPIO handler claims only GP20, so the
existing encoder callback can continue handling GP8–10. No SPI accesses or mode
changes run inside the ISR: it checks the driver's software mode and records
`TRANSCEIVER_SENT` or `TRANSCEIVER_RECEIVED`. The main loop takes these flags
atomically with `transceiver_take_events()`.

## Step 5: Send a fixed message (10.14.3–10.14.4)

`radio_tx_test.uf2` sends `Hallo` every three seconds. Sending follows standby,
5 ms wait, FIFO loading, TX, DIO0 completion, standby, 5 ms wait, RX. The main
loop waits for completion without blocking encoder handling. LED1 toggles on
completion, with LCD and USB status. A completion event confirms local emission,
not reception by the peer. Pending received packets take priority over sending.

Set the two address numbers at the top of [`tx_test.c`](tx_test.c):

```c
#define COURSE_NODE_ADDRESS 1
#define COURSE_RECIPIENT    2
```

Edit these values before building each board. Address settings no longer come
from JSON or CMake `-D` options. Set your assigned frequency in `rfm69c.c`, then build:

```sh
cmake -S examples/radio -B build-radio
cmake --build build-radio --target radio_tx_test -j2
```

Use a complete board power cycle before testing the supplied FIFO test.

## Step 6: Receive and display (10.15)

`radio_rx_test.uf2` stays in RX. On a PayloadReady interrupt it reads the packet
in the main loop, displays sender and text on the LCD, toggles LED1 and prints
the packet to USB CDC. Received text is limited to 16 bytes and NUL-terminated.

Set the local address at the top of [`rx_test.c`](rx_test.c) to 2:

```c
#define COURSE_NODE_ADDRESS 2
```

Then build node 2 with the same assigned frequency group:

```sh
cmake -S examples/radio -B build-radio-node2 -DPICO_SDK_PATH="$PWD/.deps/pico-sdk"
cmake --build build-radio-node2 --target radio_rx_test -j2
```

Host tests exercise IRQ classification and atomic consumption, the transmit
sequence, initialization failure, frequency/power encoding, short-message
padding, full 16-byte messages, broadcast and unicast packet parsing:

```sh
cmake -S examples/radio -B build-radio-host -DCOURSE_HOST_TESTS=ON
cmake --build build-radio-host
ctest --test-dir build-radio-host --output-on-failure
```

These simulations and successful cross-compilation do not verify physical SPI,
interrupt wiring, antenna, actual RF reception or the LCD on your board.

## Step 7: Bidirectional text messaging (10.16)

Edit just these two lines at the top of [`main.c`](main.c):

```c
#define COURSE_NODE_ADDRESS 1  // This board
#define COURSE_RECIPIENT    2  // Other board
```

Build and save/flash the first board. Swap the numbers to `2` and `1`, then
build and flash the second board. Both boards must use the same frequency group:

```sh
# With main.c set to local 1, recipient 2:
cmake --build build-radio --target radio_messenger -j2
# Save/flash build-radio/radio_messenger.uf2, then edit main.c to 2 and 1.
cmake --build build-radio-node2 --target radio_messenger -j2
```

- Idle mode listens in RX and displays the latest received message.
- Hold the encoder button for at least three seconds, then release to enter editing.
- Rotate to select A–Z, as in the existing chapter 8 exercise.
- Short-press to append the selected character. At most 16 characters are stored.
- Hold for three seconds and release to send the confirmed characters and leave
  editing. An empty message cancels editing. The unconfirmed preview is not sent.
- On local send completion, return through standby to RX. Incoming messages
  received during editing are saved and displayed after editing/sending ends.

A scripted host test also checks editing, deferred sending, receive-during-edit,
the 16-character limit and empty-edit cancellation.

The shared encoder now permits an `ENCODER_LONG_PRESS_MS` compile setting. Only
this messenger sets 3000 ms; the existing chapter 8 example retains its 1000 ms
default. GP20 uses the raw SDK IRQ handler alongside the encoder callback.

Following that sequence, artifacts are `build-radio/radio_messenger.uf2` (node 1)
and `build-radio-node2/radio_messenger.uf2` (node 2). Rebuilding either directory
always uses the current source values; directory names do not select addresses.
The checked-in source defaults to node 1. All firmware enables USB CDC and
disables UART because the LCD occupies GP0/1. Sending waits for DIO0 completion;
there is no acknowledgment or retransmission protocol in this chapter's driver.
Hardware assembly (10.8) and all physical SPI/RF/LCD/encoder checks still need to
be performed on the course boards. No flashing or over-the-air test was run here.
