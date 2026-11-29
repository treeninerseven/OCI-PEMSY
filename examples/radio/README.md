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
