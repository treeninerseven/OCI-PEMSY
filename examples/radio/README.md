# Chapter 10: Radio operation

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

The course-supplied `rfm69c.c` and its header are absent from this checkout.
The supplied `testSPI()` and the later initialization, transmit and receive
milestones cannot yet be integrated. A successful build is not a physical SPI
or radio test. No radio transmission is performed by this library.

## Step 2: Standalone FIFO check (10.12)

`spi_test.c` provides a small local FIFO check while the supplied `testSPI()` is
unavailable. It writes 16 known bytes to FIFO address 0, reads them back, and
compares all 16 bytes. It does not configure or start radio transmission.

```sh
cmake --build build-radio --target radio_spi_test -j2
```

Flash `build-radio/radio_spi_test.uf2`, then **disconnect and reconnect board
power**. This ensures the RFM69W starts in standby with an empty FIFO. Pico reset
alone does not reset the radio. The transaction runs once per boot; the LCD and
LED1 show PASS/green or FAIL/red. The existing LED driver assumes HIGH is green;
confirm the actual LED polarity on your board. USB CDC repeats the result every
two seconds. A passing FIFO check verifies the local SPI connection only.

Next, supply the original course `rfm69c.c` and its header to integrate 10.13–10.16:
radio configuration, DIO0/GP20 completion interrupts, fixed-message TX/RX, then
encoder/LCD messaging. No frequency or node address is selected by this SPI test.
