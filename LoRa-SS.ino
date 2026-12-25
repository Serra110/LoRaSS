/*
  LoRa-SS.ino - basic LoRa TX template for the LoRaSS board

  Board: Raspberry Pi Pico (RP2040) + SX1262IMLTRT
  Core:  Earle Philhower arduino-pico
  Libs:  RadioLib

  Pin map (from the LoRaSS KiCad PCB/schematic in this repo):
    SX1262 SCK   -> GPIO18 (pad 24)  SPI0 SCK
    SX1262 MOSI  -> GPIO19 (pad 25)  SPI0 TX
    SX1262 MISO  -> GPIO16 (pad 21)  SPI0 RX
    SX1262 NSS   -> GPIO17 (pad 22)
    SX1262 DIO1  -> GPIO22 (pad 29)
    SX1262 NRST  -> GPIO20 (pad 26)
    SX1262 BUSY  -> GPIO21 (pad 27)
    SX1262 DIO2  -> PE4259 RF switch (not connected to Pico)

    OLED SDA/SCL -> GPIO7 / GPIO8 (I2C)
    Buzzer       -> GPIO0
    LED          -> GPIO1 (through R2 220 ohm)
    SW1..SW5     -> GPIO2, GPIO3, GPIO4, GPIO5, GPIO6 (to GND, use INPUT_PULLUP)

  Notes:
  - GPIO numbers are RP2040 GPIO numbers.
  - DIO2 goes to the PE4259, so setDio2AsRfSwitch(true) is needed.
  - Change frequency/power to match your region.
*/

#include <Arduino.h>
#include <SPI.h>
#include <RadioLib.h>

// SX1262
static const uint8_t PIN_SX_SCK  = 18;
static const uint8_t PIN_SX_MOSI = 19;
static const uint8_t PIN_SX_MISO = 16;
static const uint8_t PIN_SX_NSS  = 17;
static const uint8_t PIN_SX_DIO1 = 22;
static const uint8_t PIN_SX_NRST = 20;
static const uint8_t PIN_SX_BUSY = 21;

// Board I/O
static const uint8_t PIN_BUZZER = 0;
static const uint8_t PIN_LED    = 1;
static const uint8_t PIN_SW1    = 2;
static const uint8_t PIN_SW2    = 3;
static const uint8_t PIN_SW3    = 4;
static const uint8_t PIN_SW4    = 5;
static const uint8_t PIN_SW5    = 6;
static const uint8_t PIN_SDA    = 7;
static const uint8_t PIN_SCL    = 8;

// RadioLib: Module(cs, irq, rst, busy, spi)
SX1262 radio = new Module(PIN_SX_NSS, PIN_SX_DIO1, PIN_SX_NRST, PIN_SX_BUSY, SPI);

// Radio settings (adjust for your region)
static const float    LORA_FREQ_MHZ = 868.0;
static const float    LORA_BW_KHZ   = 125.0;
static const uint8_t  LORA_SF       = 7;
static const uint8_t  LORA_CR       = 5;    // 4/5
static const uint8_t  LORA_SYNC     = 0x12;
static const int8_t   LORA_POWER    = 14;   // dBm
static const uint16_t LORA_PREAMBLE = 8;

static uint32_t counter = 0;
static unsigned long lastTx = 0;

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
  unsigned long t0 = millis();
  while (!Serial && (millis() - t0 < 3000)) delay(10);

  Serial.println();
  Serial.println(F("LoRaSS TX template"));
  Serial.println(F("Pins: NSS=17 DIO1=22 NRST=20 BUSY=21 SCK=18 MOSI=19 MISO=16"));

  SPI.setSCK(PIN_SX_SCK);
  SPI.setTX(PIN_SX_MOSI);
  SPI.setRX(PIN_SX_MISO);
  SPI.begin();

  Serial.print(F("Starting SX1262... "));
  int state = radio.begin(LORA_FREQ_MHZ, LORA_BW_KHZ, LORA_SF, LORA_CR,
                          LORA_SYNC, LORA_POWER, LORA_PREAMBLE);
  if (state != RADIOLIB_ERR_NONE) {
    Serial.print(F("failed, code "));
    Serial.println(state);
    while (true) delay(1000);
  }
  Serial.println(F("ok"));

  // DIO2 controls the PE4259 RF switch on this board
  radio.setDio2AsRfSwitch(true);

  Serial.println(F("Ready."));
}

void loop() {
  if (millis() - lastTx < 5000) return;
  lastTx = millis();

  char msg[48];
  snprintf(msg, sizeof(msg), "LoRaSS hello #%lu", (unsigned long)counter++);

  Serial.print(F("TX: "));
  Serial.println(msg);

  digitalWrite(PIN_LED, HIGH);
  int state = radio.transmit((uint8_t*)msg, strlen(msg));
  digitalWrite(PIN_LED, LOW);

  if (state == RADIOLIB_ERR_NONE) {
    Serial.println(F("TX ok"));
  } else {
    Serial.print(F("TX failed, code "));
    Serial.println(state);
  }
}
