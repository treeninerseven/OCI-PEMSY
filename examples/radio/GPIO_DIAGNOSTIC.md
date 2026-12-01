# Whole-board GPIO diagnostic

For the RP2040 Pico on the course PEMSY board, with its soldered LCD,
encoder, LEDs and RFM69 module. Source: `gpio_diagnostic.c`.

## Use

Flash `firmware/chapter10/board_gpio_diagnostic.uf2` via BOOTSEL / `RPI-RP2`,
then completely disconnect all board power and reconnect. The radio must also
lose power: Pico-only reset does not clear its FIFO or operating mode.

Open the Pico USB serial port (115200 is fine). UART on GP0/1 is disabled.
Results are also printed when a terminal connects after startup.

The firmware first writes bytes `00 01 ... 0F` to the radio FIFO and reads
16 bytes back, once per boot, using the existing 500 kHz SPI driver. It prints
the expected bytes, actual bytes, transfer return status and FIFO PASS/FAIL.
Transfer status alone does not confirm the radio responded. No radio TX/RX
initialization or mode-wait loops are used.

It then scans GP0 through GP22, GP25, GP26, GP27 and GP28 in that order,
repeating continuously. Each selected pin has a LOW phase of two seconds,
then a HIGH phase of two seconds, subject to the restrictions below.
One full scan takes approximately 108 seconds. USB logs identify the GPIO,
physical header pin, mode, requested level and measured digital input.
Physical pin 0 in a log means the onboard GP25 LED, with no header pin.
The LCD is not used to display results; its appearance may change during tests.

Use a multimeter in DC voltage mode between the selected GPIO and GND.
For output tests expect approximately 0 V / 3.3 V. Compare Pico and peripheral
ends of the same signal, and compare the good and failing boards. A digital
MATCH checks the Pico pad's logic threshold; it does not prove a good voltage,
solder joint, peripheral connection or SPI communication.

## USB commands

Enter each command followed by Enter:

| Command | Action |
| --- | --- |
| `17` | Repeat GP17 LOW/HIGH continuously, two seconds per level |
| Any other GPIO in the scan | Select that pin, respecting its mode below |
| `a` | Restart the automatic scan at GP0 |
| `r` | Print cached boot FIFO results, without another FIFO transaction |
| `h` | Show help |

For the current radio failure, start with `r` to capture the actual FIFO data,
then select `17`, `18` and `19` in turn for slow output measurements. Select
`16` to observe MISO using weak pulls with NSS inactive. This cannot verify
MISO during an actual transaction. Send the good and failing board logs for
comparison. Do not interpret all-zero or all-FF data as identifying one unique
fault; supply, wiring, peripheral state and signal integrity can all matter.

## Pin coverage and restrictions

| GPIO | Board function | Test |
| --- | --- | --- |
| 0, 1, 3-7 | LCD contrast, E, RS, D4-D7 | Active LOW/HIGH output |
| 2 | LCD RW | Held LOW; no HIGH test on the soldered 5 V LCD |
| 8-10 | Encoder B/A/button | Input with alternating weak pull-down/pull-up |
| 11, 14, 15 | Course LEDs | Active LOW/HIGH output |
| 12, 13 | Unspecified header load | Input with alternating weak pulls |
| 16 | Radio MISO | Input with alternating weak pulls |
| 17-19 | Radio NSS/SCK/MOSI | Active LOW/HIGH output |
| 20 | Radio DIO0 | Input with alternating weak pulls |
| 21, 22, 26-28 | Unspecified header / ADC loads | Input with alternating weak pulls |
| 25 | Pico onboard LED | Active LOW/HIGH output |
| 23, 24, 29 | Pico SMPS control, VBUS sense, VSYS sense | Untouched |

Weak pulls are deliberately not push-pull outputs. A module output, a pressed
button, an encoder contact or another load may override them, so the resulting
logic level is an observation, not an automatic PASS/FAIL. Rotate the encoder
or press/release its button while monitoring its selected pin. Unconnected
inputs in the all-pin snapshot can float.

LCD E stays LOW except when testing E; LCD RW always stays LOW so the 5 V LCD
does not drive the data bus. NSS stays HIGH except when testing NSS. SCK and
MOSI stay LOW except during the boot SPI transaction or their individual tests.
Only one selected pin changes at a time; the remaining pins use these idle
states or remain inputs. Disconnect additional external circuits before testing
the known output pins if they would conflict with the course board pinout.

## Build

From the repository root:

```sh
export PATH="$PWD/.deps/python/cmake/data/bin:$PWD/.deps/arm-gnu-toolchain-14.2.rel1-aarch64-arm-none-eabi/bin:$PATH"
cmake -S examples/radio -B build-radio -DPICO_SDK_PATH="$PWD/.deps/pico-sdk"
cmake --build build-radio --target board_gpio_diagnostic -j2
```

Output: `build-radio/board_gpio_diagnostic.uf2`. Cross-compilation and UF2
format checks do not verify physical GPIO voltages or the soldered peripherals.
