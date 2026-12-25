# LoRaSS

LoRaSS is a custom LoRa messaging board designed to exchange short messages over radio between two (or more) devices. It uses a Raspberry Pi Pico (RP2040) as the controller and a Semtech SX1262 sub-GHz LoRa transceiver for wireless communication.

The board includes 5 push buttons (4 for message input/selection and 1 for send/action), an SSD1306 OLED display to preview and read messages, an LED, and a buzzer for visual/audio feedback when messages are received.

## How it works

1. The **RP2040 (Raspberry Pi Pico)** runs the firmware and handles button input, display updates, and message logic.
2. Messages are composed using the 4 input buttons and sent with the 5th button.
3. The **SX1262** transmits/receives LoRa packets over the 868/915 MHz band (configured in firmware; adjust for your region).
4. The **OLED (SSD1306, I2C)** shows outgoing/received messages and status.
5. The **LED and buzzer** provide feedback when a message is received/sent.

## ICs / main components and what they do

| Component | Part | What it does |
|---|---|---|
| MCU | **Raspberry Pi Pico (RP2040, SC0915)** | Main controller. Runs firmware, reads buttons, drives OLED/buzzer/LED, and controls the LoRa radio over SPI. |
| LoRa transceiver | **Semtech SX1262IMLTRT** | Sub-GHz LoRa/(G)FSK radio transceiver. Modulates/demodulates packets and handles LoRa radio operations (frequency, SF, BW, TX power, etc.). |
| RF balun/filter | **Johanson 0900FM15K0039E** | 868/915 MHz impedance-matched balun/filter between the SX1262 RF pins and the 50 Ω RF path. Helps with matching/filtering for the target band. |
| RF switch | **pSemi PE4259-63** | SPDT RF switch used in the RF front-end to route TX/RX RF paths. Controlled by SX1262 `DIO2` (automatic RF switching). |
| Reference clock | **32 MHz crystal (3225, 4-pin)** | Provides the reference clock for the SX1262 (XTA/XTB). Case pins are grounded. |
| Display | **SSD1306 OLED (128x64, I2C)** | Shows message/status UI. Connected to RP2040 I2C0 (`SDA=GPIO8`, `SCL=GPIO9`). |
| User I/O | **5x tactile buttons, LED, buzzer** | Buttons for input/send; LED/buzzer for feedback. |

## Pin map (RP2040 GPIO)

| Function | GPIO |
|---|---:|
| SX1262 SCK / MOSI / MISO | GPIO18 / GPIO19 / GPIO20 (SPI0) |
| SX1262 NSS | GPIO17 |
| SX1262 DIO1 | GPIO16 |
| SX1262 BUSY | GPIO21 |
| SX1262 NRST | GPIO22 |
| SX1262 DIO2 | to PE4259 RF switch (not a Pico GPIO) |
| OLED SDA / SCL | GPIO8 / GPIO9 |
| Buzzer | GPIO0 |
| LED | GPIO1 |
| SW1 / SW2 / SW3 / SW4 / SW5 (send) | GPIO2 / GPIO3 / GPIO4 / GPIO5 / GPIO6 |

## Hardware design

The PCB integrates the Pico, SX1262 RF section (SX1262 + 32 MHz crystal + 0900FM15K0039E balun/filter + PE4259 RF switch + matching passives), SSD1306 OLED, 5 buttons, buzzer, and LED.

### 3D Model

![3D model of the LoRaSS PCB](assets/3d-model.png)

### Schematic

![LoRaSS schematic](assets/schematic.png)

## Firmware

Firmware is provided in [`LoRa-SS.ino`](./LoRa-SS.ino) (Arduino-Pico / Earle Philhower core + RadioLib).

It is a **basic LoRa transmit template** that:
- initializes the SX1262 with the correct LoRaSS pin map,
- enables `DIO2` as RF switch control (`PE4259`),
- transmits a simple "hello" packet periodically over LoRa (868 MHz example).

You can extend it with the OLED UI, button message composition, and RX handling.

### Build (Arduino IDE)
1. Install **Raspberry Pi Pico/RP2040** board support (Earle Philhower).
2. Install **RadioLib** library (and Adafruit SSD1306/GFX if you add display code).
3. Select a Raspberry Pi Pico board, open `LoRa-SS.ino`, compile and upload.

## BOM

See [`BOM.csv`](./BOM.csv). Before ordering, confirm the antenna/connector choice, passive package values, and RF layout/fabrication constraints for your revision.

## Notes / status

- This was my first project with an RF/antenna section and SMD components.
- Verify RF layout/impedance, DRC/ERC, and component footprints before manufacturing.

## License / files

KiCad source files are in [`LoRa/`](./LoRa/). Production files are in [`LoRa/production/`](./LoRa/production/).
