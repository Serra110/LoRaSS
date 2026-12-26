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

| Item | Qty | Refs | Price (approx) | Link |
|---|---:|---|---:|---|
| PCB | 1 |  | $7.98 | https://jlcpcb.com/ |
| Raspberry Pi Pico (SC0915) | 1 | A1 | $4.00 | [Mouser](https://pt.mouser.com/en/ProductDetail/Raspberry-Pi/SC0915?qs=T%252BzbugeAwjgnLi4azxXVFA%3D%3D) |
| SSD1306 OLED 0.96" 128x64 I2C | 1 | Brd1 | $5.50 | [Mouser](https://pt.mouser.com/en/ProductDetail/Seeed-Studio/104020248?qs=Wj%2FVkw3K%252BMBl7QXsbz26sw%3D%3D) |
| Buzzer 12x9.5mm | 1 | BZ1 | $0.54 | [Mouser](https://pt.mouser.com/en/ProductDetail/Same-Sky/CPT-1206-3TH-T?qs=yc9RBI4tIAKYHH28DxdKQw%3D%3D) |
| SX1262IMLTRT (LoRa transceiver) | 1 | U1 | $9.10 | [DigiKey](https://www.digikey.pt/en/products/detail/semtech-corporation/SX1262IMLTRT/8564372) |
| 0900FM15K0039E balun/filter | 1 | FL1 | $0.60 | [DigiKey](https://www.digikey.pt/pt/products/detail/johanson-technology-inc/0900FM15K0039001E/16639329) |
| PE4259-63 RF switch (SOT-363) | 1 | U5 | $1.60 | [Micros](https://www.micros.com.pl/en/product/uipe4259,58317.html) |
| 32MHz crystal (3225 4-pin) | 1 | Y1 | $0.73 | [Mouser](https://pt.mouser.com/en/ProductDetail/KYOCERA-AVX/CX3225GB25000D0HPQCC?qs=k8ubvZJoN9AIqTA9LWnhNw%3D%3D) |
| Antenna 868/915MHz (compatible with 1x01 2.54mm) | 1 | AE1 | TBD | cable (choose antenna) |
| LED 5mm | 1 | D1 | $0.10 | [Mouser](https://pt.mouser.com/en/ProductDetail/Kingbright/WP7113ID?qs=58VeF%2FJ4L5Z8G7mKQmZ3yQ%3D%3D) |
| Tactile push button 6x6mm | 5 | SW1-SW5 | $1.50 | [Mouser](https://pt.mouser.com/en/ProductDetail/TE-Connectivity-Alcoswitch/2506469-1?qs=CoAU%2FpHVZXyDh6lTbTwIUg%3D%3D) |
| 100nF capacitor (0402 SMD) | 2 | C2,C3 | $0.20 | [Mouser](https://pt.mouser.com/en/ProductDetail/KYOCERA-AVX/530L104KT16?qs=QpmGXVUTftFdepSw2gpy%2FA%3D%3D) |
| 100nF capacitor (THT disc 5mm) | 2 | C10,C12 | $0.20 | [Mouser](https://pt.mouser.com/en/ProductDetail/KYOCERA-AVX/530L104KT16?qs=QpmGXVUTftFdepSw2gpy%2FA%3D%3D) |
| 10uF capacitor (THT radial 5mm) | 2 | C11,C13 | $0.40 | [Mouser](https://pt.mouser.com/en/ProductDetail/KYOCERA-AVX/KGM21FS61E106KU?qs=Jm2GQyTW%2FbjGoYDWF3ZwEw%3D%3D) |
| 470nF capacitor (0402) | 1 | C1 | $0.32 | [Mouser](https://pt.mouser.com/en/ProductDetail/Samsung-Electro-Mechanics/CL10B474KA8NNWC?qs=X6jEic%2FHinDV1hmC7asCig%3D%3D) |
| 47nF capacitor (0402) | 1 | C9 | $0.42 | [Mouser](https://pt.mouser.com/en/ProductDetail/TDK/CEU3E2X7R1H473M080AE?qs=xLDY6iXSiQaAymqHkImCEA%3D%3D) |
| 47pF capacitor (0402) | 1 | C8 | $0.52 | [Mouser](https://pt.mouser.com/en/ProductDetail/KYOCERA-AVX/KGM15ACG1H470FM?qs=Jm2GQyTW%2FbgIyNs%2FioScQA%3D%3D) |
| 39pF capacitor (0402) | 1 | C4 | $0.60 | [Mouser](https://pt.mouser.com/en/ProductDetail/Vishay-Vitramon/VJ0603A390JXBAC?qs=sA3qAAQcQeHq1deNQJSkbg%3D%3D) |
| 3.3pF capacitor (0402 NP0) | 2 | C5,C6 | $0.78 | [Mouser](https://pt.mouser.com/en/ProductDetail/Murata-Electronics/GCQ0335C1H3R3CB01D?qs=HoCaDK9Nz5c23Sa4x957xg%3D%3D) |
| 1nF capacitor (0402) | 1 | C7 | $1.32 | [Mouser](https://pt.mouser.com/en/ProductDetail/Vishay-BC-Components/K102J15C0GF53H5G?qs=DPoM0jnrROVTxjmlWxnrvw%3D%3D) |
| 15uH inductor (0402) | 1 | L1 | $0.32 | [Mouser](https://pt.mouser.com/en/ProductDetail/TAIYO-YUDEN/LBC2518T150M?qs=I6KAKw0tg2xiHSKulBekew%3D%3D) |
| 9.1nH inductor (0402) | 1 | L2 | $0.29 | [Mouser](https://pt.mouser.com/en/ProductDetail/Murata-Electronics/LQG15HS9N1J02D?qs=QzBtWTOodeXkN7vN7fM4oA%3D%3D) |
| 47nH inductor (0402) | 1 | L3 | $0.31 | [Mouser](https://pt.mouser.com/en/ProductDetail/Murata-Electronics/LQG15HS47NJ02D?qs=QzBtWTOodeXyq%2F0kq1Z5%2Bw%3D%3D) |
| 100 ohm resistor (0402) | 1 | R1 | $0.24 | [Mouser](https://pt.mouser.com/en/ProductDetail/Kamaya/RMC1-20-101JPA?qs=%252B6g0mu59x7KcBRt8%2FQXzrw%3D%3D) |
| 220 ohm resistor (THT) | 1 | R2 | $0.30 | [Mouser](https://pt.mouser.com/en/ProductDetail/Kamaya/RMC20K221FTP?qs=mAH9sUMRCtvxEbl2XnaHKQ%3D%3D) |

Full CSV: [`BOM.csv`](./BOM.csv).


- This was my first project with an RF/antenna section and SMD components
- Verify RF stuff since im not pro

## License / files

KiCad source files are in [`LoRa/`](./LoRa/). Production files are in [`LoRa/production/`](./LoRa/production/).
## Note
somehow claude code is contributor,i dont have neither use claude, i used opencode to ship the project that was in another folder to here, since i didnt have time and i was dealing with the README, big pickle model decided to larp as claude sonnet 5.2 and said that he was claude...
