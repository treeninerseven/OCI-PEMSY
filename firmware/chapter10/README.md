# Chapter 10 RP2040 Pico firmware

`board_gpio_diagnostic.uf2` tests the whole board: cached boot SPI FIFO byte
comparison plus a repeating GPIO scan (LOW/HIGH, two seconds each). USB serial
accepts a GPIO number followed by Enter to repeat just that pin. Input-only
and LCD safety restrictions apply; see the
[diagnostic instructions](../../examples/radio/GPIO_DIAGNOSTIC.md).

`radio_nss_toggle.uf2` is a standalone GPIO test built from source commit
`0e8391d`: NSS on GP17 (physical pin 22) starts HIGH and alternates HIGH/LOW
every two seconds. Flash via BOOTSEL / `RPI-RP2`. It does not initialize SPI
or the radio. Cross-compilation passed; physical operation is unverified.

The node firmware listed below uses the following source and settings.

Rebuilt from the chapter 10 sources with group 4 frequency settings.
Node 1 uses source addresses 1 → 2; node 2 uses 2 → 1.
The checked-in source defaults to node 1; edit its address lines to build node 2.
Built using Pico SDK 2.1.1 and Arm GNU Toolchain 14.2.Rel1.

All radio firmware here uses **course group 4 (869.86 MHz)** and an initial
transmit power of **-8 dBm**. Confirm your assigned group before using TX or
messenger firmware; rebuild for another group as described in
[the project README](../../examples/radio/README.md).

| Directory | Local address | Default recipient |
| --- | --- | --- |
| `node1` | 1 | 2 |
| `node2` | 2 | 1 |

| UF2 | Purpose |
| --- | --- |
| `node1/radio_spi_test.uf2` | Local FIFO/SPI test; does not transmit |
| `node1/radio_tx_test.uf2` | Sends `Hallo` to node 2 every three seconds |
| `node1/radio_rx_test.uf2` | Receives messages addressed to node 1 or broadcast |
| `node2/radio_rx_test.uf2` | Receives messages addressed to node 2 or broadcast |
| `node1/radio_messenger.uf2` | Bidirectional text messaging as node 1 |
| `node2/radio_messenger.uf2` | Bidirectional text messaging as node 2 |

For two-way messaging, use one messenger image per board. Hold the encoder
button for three seconds and release to enter editing, rotate to select A-Z,
short-press to confirm each character, then hold for three seconds and release
to send. Maximum text length is 16 bytes.

Flash via BOOTSEL / `RPI-RP2`, then fully disconnect and reconnect power to reset
both the Pico and radio. Requires the course RFM69W-compatible radio and wiring;
these images do not implement an RFM95/SX127x driver.

Cross-compilation succeeded; packaged UF2 block headers and SHA-256 hashes were
checked. Physical flashing, SPI, LCD, encoder and RF operation have not been
verified. The supplied driver's mode waits can block if hardware does not
respond. No receive acknowledgment or automatic retry is implemented.

Verify downloads from this directory with `sha256sum -c SHA256SUMS`.
