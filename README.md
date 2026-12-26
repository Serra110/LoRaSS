# LoRaSS

LoRaSS is a custom LoRa  board designed to exchange short messages over radio between two (or more) devices. It uses rasp pi pico, my fav board and a SX1262 LoRa transceiver for wireless communication.

The board includes 5 push buttons (4 for message input/selection and 1 for send/action), an SSD1306 OLED display to preview and read messages, an LED, and a buzzer for visual/audio when stuff come and go

## How it works

1. The **Rasp pi pico** runs the firmware and handles button input, display updates, and message logic.
2. Messages are composed using the 4 input buttons and sent with the 5th button.
3. The **SX1262** transmits/receives LoRa packets over the 868/915 MHz band (configured in firmware, even tho i believe hardware is made for 868 so idk if 915 works.
4. The **OLED** shows outgoing/received messages and status.
5. The **LED and buzzer** provide feedback when a message is received/sent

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

## Hardware design

The PCB integrates the Pico, SX1262 RF section (SX1262 + 32 MHz crystal + 0900FM15K0039E balun/filter + PE4259 RF switch + matching passives) (whatever this lingo means), SSD1306 OLED, 5 buttons, buzzer, and LED.

### 3D Model

<img width="1597" height="1291" alt="image" src="https://github.com/user-attachments/assets/4b4925be-e42e-4e2b-b8ff-831d89195034" />
no art since no time :(

### Schematic

<img width="761" height="548" alt="image" src="https://github.com/user-attachments/assets/f8dabead-31e0-4d5a-a2a3-375503c2493b" />


## Firmware

Firmware is provided in [`LoRa-SS.ino`](./LoRa-SS.ino).

It is a **basic LoRa transmit template** that:
- initializes the SX1262 with the correct LoRaSS pin map
- transmits a simple "hello" packet periodically over LoRa.

## BOM

See [`BOM.csv`](./BOM.csv).

- This was my first project with an RF/antenna section and SMD components
- Verify RF stuff since im not pro

## License / files

KiCad source files are in [`LoRa/`](./LoRa/). Production files are in [`LoRa/production/`](./LoRa/production/).
