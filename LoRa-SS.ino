/*
  LoRa-SS.ino - Basic SX1262 LoRa transmit template for LoRaSS board

  Board: Raspberry Pi Pico (RP2040) + Semtech SX1262IMLTRT
  Core:  Earle Philhower "arduino-pico" (RP2040)
  Libs:  RadioLib, SPI

  Pin map (verified against LoRaSS KiCad schematic/PCB):
    SX1262 SCK   -> GPIO18  (SPI0 SCK)
    SX1262 MOSI  -> GPIO19  (SPI0 TX/MOSI)
    SX1262 MISO  -> GPIO20  (SPI0 RX/MISO)
    SX1262 NSS   -> GPIO17  (SX_NSS)
    SX1262 DIO1  -> GPIO16  (SX_DIO1, IRQ)
    SX1262 NRST  -> GPIO22  (SX_NRST)
    SX1262 BUSY  -> GPIO21  (SX_BUSY)
    SX1262 DIO2  -> PE4259 RF switch control (not connected to Pico GPIO)

    OLED SDA/SCL -> GPIO8 / GPIO9 (I2C0)
    Buzzer       -> GPIO0
    LED          -> GPIO1 (via 220 ohm resistor)
    SW1..SW5     -> GPIO2, GPIO3, GPIO4, GPIO5, GPIO6 (buttons to GND)

  Notes:
  - GPIO numbers are RP2040 GPIO numbers (Earle Philhower core).
  - DIO2 is wired to the PE4259 RF switch, so setDio2AsRfSwitch(true) is required.
  - Adjust frequency/power for your region and regulations.
*/

#include <Arduino.h>
#include <SPI.h>
#include <RadioLib.h>

// --- SX1262 pin mapping (verified) ---
static constexpr uint8_t PIN_SX_SCK  = 18;
static constexpr uint8_t PIN_SX_MOSI = 19;
static constexpr uint8_t PIN_SX_MISO = 20;
static constexpr uint8_t PIN_SX_NSS  = 17;
static constexpr uint8_t PIN_SX_DIO1 = 16;
static constexpr uint8_t PIN_SX_NRST = 22;
static constexpr uint8_t PIN_SX_BUSY = 21;

// Board I/O
static constexpr uint8_t PIN_BUZZER = 0;
static constexpr uint8_t PIN_LED    = 1;
static constexpr uint8_t PIN_SW1    = 2;
static constexpr uint8_t PIN_SW2    = 3;
static constexpr uint8_t PIN_SW3    = 4;
static constexpr uint8_t PIN_SW4    = 5;
static constexpr uint8_t PIN_SW5    = 6;
static constexpr uint8_t PIN_SDA    = 8;
static constexpr uint8_t PIN_SCL    = 9;

// RadioLib module: Module(cs, irq, rst, busy, spi)
SX1262 radio = new Module(PIN_SX_NSS, PIN_SX_DIO1, PIN_SX_NRST, PIN_SX_BUSY, SPI);

// --- Radio parameters (adjust for your region/regulatory limits) ---
static constexpr float    RADIO_FREQ_MHZ = 868.0;
static constexpr float    RADIO_BW_KHZ   = 125.0;
static constexpr uint8_t  RADIO_SF       = 7;
static constexpr uint8_t  RADIO_CR       = 5;      // 4/5
static constexpr uint8_t  RADIO_SYNCWORD = 0x12;   // private network (0x34 = LoRaWAN public)
static constexpr int8_t   RADIO_TX_DBM   = 14;
static constexpr uint16_t RADIO_PREAMBLE = 8;

static constexpr unsigned long TX_INTERVAL_MS = 5000;
static uint32_t txCount = 0;
static unsigned long lastTxMs = 0;

void printRadioError(const char *action, int16_t state) {
  Serial.print(F("[LoRa] "));
  Serial.print(action);
  Serial.print(F(" failed, code "));
  Serial.println(state);
}

void setup() {
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_LED, LOW);
  digitalWrite(PIN_BUZZER, LOW);

  pinMode(PIN_SW1, INPUT_PULLUP);
  pinMode(PIN_SW2, INPUT_PULLUP);
  pinMode(PIN_SW3, INPUT_PULLUP);
  pinMode(PIN_SW4, INPUT_PULLUP);
  pinMode(PIN_SW5, INPUT_PULLUP);

  Serial.begin(115200);
  unsigned long start = millis();
  while (!Serial && (millis() - start < 3000)) {
    delay(10);
  }

  Serial.println();
  Serial.println(F("=== LoRaSS: RP2040 + SX1262 TX template ==="));
  Serial.println(F("Pins: NSS=17 DIO1=16 NRST=22 BUSY=21 SCK=18 MOSI=19 MISO=20"));

  // Configure SPI0 pins explicitly (Earle Philhower arduino-pico core).
  SPI.setSCK(PIN_SX_SCK);
  SPI.setTX(PIN_SX_MOSI);
  SPI.setRX(PIN_SX_MISO);
  SPI.begin();

  Serial.print(F("[LoRa] Initializing SX1262 ... "));
  int16_t state = radio.begin(RADIO_FREQ_MHZ, RADIO_BW_KHZ, RADIO_SF, RADIO_CR,
                              RADIO_SYNCWORD, RADIO_TX_DBM, RADIO_PREAMBLE);
  if (state != RADIOLIB_ERR_NONE) {
    Serial.println(F("FAILED"));
    printRadioError("begin", state);
    Serial.println(F("[LoRa] Check wiring, power, crystal, and pin mapping."));
    while (true) {
      delay(1000);
    }
  }
  Serial.println(F("OK"));

  // DIO2 controls the PE4259 RF switch on this board.
  state = radio.setDio2AsRfSwitch(true);
  if (state != RADIOLIB_ERR_NONE) {
    printRadioError("setDio2AsRfSwitch", state);
  }

  Serial.print(F("[LoRa] Frequency: ")); Serial.print(RADIO_FREQ_MHZ); Serial.println(F(" MHz"));
  Serial.print(F("[LoRa] SF: "));        Serial.println(RADIO_SF);
  Serial.print(F("[LoRa] TX power: "));  Serial.print(RADIO_TX_DBM);   Serial.println(F(" dBm"));
  Serial.println(F("[LoRa] Ready."));
}

void loop() {
  unsigned long now = millis();
  if (now - lastTxMs < TX_INTERVAL_MS) {
    return;
  }
  lastTxMs = now;

  char payload[64];
  snprintf(payload, sizeof(payload), "LoRaSS hello #%lu", (unsigned long)txCount++);

  Serial.print(F("[LoRa] TX: "));
  Serial.println(payload);

  digitalWrite(PIN_LED, HIGH);
  int16_t state = radio.transmit((uint8_t *)payload, strlen(payload));
  digitalWrite(PIN_LED, LOW);

  if (state == RADIOLIB_ERR_NONE) {
    Serial.println(F("[LoRa] TX OK"));
  } else {
    printRadioError("transmit", state);
  }
}
