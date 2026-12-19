#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <RadioLib.h>

constexpr uint8_t PIN_BUZZER = 0;
constexpr uint8_t LED_PIN = 1;
constexpr uint8_t PIN_BUTTON_1 = 2;
constexpr uint8_t PIN_BUTTON_2 = 3;
constexpr uint8_t PIN_BUTTON_3 = 4;
constexpr uint8_t PIN_BUTTON_4 = 5;
constexpr uint8_t PIN_BUTTON_SEND = 6;
constexpr uint8_t PIN_OLED_SDA = 7;
constexpr uint8_t PIN_OLED_SCL = 8;
constexpr uint8_t PIN_SX_DIO1 = 16;
constexpr uint8_t PIN_SX_MISO = 19;
constexpr uint8_t PIN_SX_MOSI = 18;
constexpr uint8_t PIN_SX_SCK = 17;
constexpr uint8_t PIN_SX_NSS = 20;
constexpr uint8_t PIN_SX_BUSY = 21;
constexpr uint8_t PIN_SX_NRST = 22;

constexpr float RADIO_FREQUENCY_MHZ = 868.0;
constexpr float RADIO_BANDWIDTH_KHZ = 125.0;
constexpr uint8_t RADIO_SPREADING_FACTOR = 9;
constexpr uint8_t RADIO_CODING_RATE = 7;
constexpr uint8_t RADIO_OUTPUT_POWER = 22;
constexpr uint16_t RADIO_PREAMBLE_LENGTH = 8;
constexpr uint8_t RADIO_SYNC_WORD = 0x12;
constexpr uint8_t DEVICE_ID = 1;
constexpr uint8_t MAX_MESSAGE_LENGTH = 64;
constexpr uint8_t OLED_WIDTH = 128;
constexpr uint8_t OLED_HEIGHT = 64;
constexpr uint8_t OLED_ADDRESS = 0x3C;

SPIClassRP2040 radioSPI(spi0, PIN_SX_MISO, PIN_SX_NSS, PIN_SX_SCK, PIN_SX_MOSI);

Adafruit_SSD1306 oled(
    OLED_WIDTH, OLED_HEIGHT, &Wire, -1
);
Module radioModule(
    PIN_SX_NSS, PIN_SX_DIO1, PIN_SX_NRST, PIN_SX_BUSY, radioSPI, SPISettings(1000000, MSBFIRST, SPI_MODE0)
);
SX1262 radio(&radioModule);

const char* BUTTON_BANKS[] = {
    "ABCD",
    "EFGH",
    "IJKL",
    "MNOPQRSTUVWXYZ0123456789 .?!,"
};
constexpr uint8_t BUTTON_COUNT = 4;
const uint8_t BUTTON_PINS[BUTTON_COUNT] = {
    PIN_BUTTON_1,
    PIN_BUTTON_2,
    PIN_BUTTON_3,
    PIN_BUTTON_4
};
String draftMessage;
String receivedMessage;
String statusMessage = "Ready";
int selectedBank = -1;
uint32_t selectedBankTime = 0;
constexpr uint32_t CHARACTER_TIMEOUT_MS = 700;

// debounce

struct DebouncedButton {
    uint8_t pin;
    bool stableState;
    bool previousReading;
    uint32_t changeTime;
    bool fell;
};
DebouncedButton buttons[BUTTON_COUNT];
DebouncedButton sendButton;
void initializeButton(DebouncedButton& button, uint8_t pin) {
    pinMode(pin, INPUT_PULLUP);

    button.pin = pin;
    button.stableState = HIGH;
    button.previousReading = HIGH;
    button.changeTime = millis();
    button.fell = false;
}
bool buttonPressed(DebouncedButton& button) {
    bool reading = digitalRead(button.pin);
    bool pressedEvent = false;

    if (reading != button.previousReading) {
        button.previousReading = reading;
        button.changeTime = millis();
    }
     if (millis() - button.changeTime >= 25) {
        if (reading != button.stableState) {
            button.stableState = reading;

            if (reading == LOW) {
                pressedEvent = true;
                button.fell = true;
            } else {
                button.fell = false;
            }
        }
    }

    return pressedEvent;
}

bool sendButtonHeld(uint32_t holdTimeMs) {
    if (digitalRead(PIN_BUTTON_SEND) != LOW) {
        return false;
    }

    return millis() - sendButton.changeTime >= holdTimeMs;
}

void buttonLoop() {
    for (uint8_t index = 0; index < BUTTON_COUNT; index++) {
        if (!buttonPressed(buttons[index])) {
            continue;
        }

        const char* bank = BUTTON_BANKS[index];
        uint8_t bankLength = strlen(bank);

        if (selectedBank == index
            && draftMessage.length() > 0) {
            char lastCharacter = draftMessage.charAt(
                draftMessage.length() - 1
            );

            const char* position = strchr(bank, lastCharacter);

            if (position != nullptr) {
                draftMessage.remove(draftMessage.length() - 1);

                uint8_t bankIndex = position - bank;
                bankIndex = (bankIndex + 1) % bankLength;

                draftMessage += bank[bankIndex];
            } else {
                if (draftMessage.length() < MAX_MESSAGE_LENGTH) {
                    draftMessage += bank[0];
                }
            }
        } else {
            if (draftMessage.length() < MAX_MESSAGE_LENGTH) {
                draftMessage += bank[0];
            }
        }

        selectedBank = index;
        selectedBankTime = millis();
        updateDisplay();
    }

    if (selectedBank >= 0
        && millis() - selectedBankTime >= CHARACTER_TIMEOUT_MS) {
        selectedBank = -1;
    }

    static bool sendPressed = false;
    static uint32_t sendPressStart = 0;

    bool reading = digitalRead(PIN_BUTTON_SEND);

    if (reading == LOW && !sendPressed) {
        sendPressed = true;
        sendPressStart = millis();
    }

    if (reading == HIGH && sendPressed) {
        uint32_t duration = millis() - sendPressStart;
        sendPressed = false;
        selectedBank = -1;

        if (duration >= 1200) {
            if (draftMessage.length() > 0) {
                draftMessage.remove(draftMessage.length() - 1);
            }

            statusMessage = "Deleted";
            updateDisplay();
        } else {
            transmitDraft();
        }
    }
}

// oled

void updateDisplay() {
    oled.fillScreen(SSD1306_BLACK);
    oled.setTextColor(SSD1306_WHITE);

    oled.setTextSize(1);
    oled.setCursor(0, 0);
    oled.print("LoRaSS");

    oled.setCursor(64, 0);
    oled.print(statusMessage);

    oled.setCursor(0, 16);
    oled.print("OUT:");

    oled.setCursor(32, 16);

    if (draftMessage.length() <= 16) {
        oled.print(draftMessage);
    } else {
        for (uint8_t i = 0; i < 16; i++) {
            oled.print(draftMessage.charAt(i));
        }

        oled.setCursor(32, 24);

        for (uint8_t i = 16; i < 32 && i < draftMessage.length(); i++) {
            oled.print(draftMessage.charAt(i));
        }
    }

    oled.setCursor(0, 40);
    oled.print("IN:");

    oled.setCursor(32, 40);

    if (receivedMessage.length() <= 16) {
        oled.print(receivedMessage);
    } else {
        for (uint8_t i = 0; i < 16; i++) {
            oled.print(receivedMessage.charAt(i));
        }

        oled.setCursor(32, 48);

        for (uint8_t i = 16; i < 32 && i < receivedMessage.length(); i++) {
            oled.print(receivedMessage.charAt(i));
        }
    }

    oled.display();
}

void initializeOLED() {
    Wire.setSDA(PIN_OLED_SDA);
    Wire.setSCL(PIN_OLED_SCL);
    Wire.begin();

    if (!oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
        statusMessage = "OLED has encountered a terrible error and does not respond, c'est dead";
        return;
    }

    oled.clearDisplay();
    oled.setTextSize(1);
    oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(0, 0);
    oled.println("LoRaSS");
    oled.println("Starting, Hiiiiii");
    oled.display();
}

// message stuff
#pragma pack(push, 1)
struct LoRaPacketHeader {
    char magic[2];
    uint8_t version;
    uint8_t destination;
    uint8_t source;
    uint8_t sequence;
    uint8_t length;
};
#pragma pack(pop)

uint8_t transmitSequence = 0;
uint8_t lastReceivedSequence = 0;
uint8_t lastReceivedSource = 0;
bool hasReceivedPacket = false;

bool transmitDraft() {
    if (draftMessage.length() == 0) {
        statusMessage = "Empty";
        updateDisplay();
        return false;
    }

    if (draftMessage.length() > MAX_MESSAGE_LENGTH) {
        draftMessage = draftMessage.substring(
            0,
            MAX_MESSAGE_LENGTH
        );
    }

    transmitSequence = (transmitSequence + 1) & 0xFF;

    LoRaPacketHeader header;
    header.magic[0] = 'L';
    header.magic[1] = 'R';
    header.version = 1;
    header.destination = 0;
    header.source = DEVICE_ID;
    header.sequence = transmitSequence;
    header.length = draftMessage.length();

    uint8_t packetSize =
        sizeof(LoRaPacketHeader) + draftMessage.length();

    uint8_t packet[MAX_MESSAGE_LENGTH + sizeof(LoRaPacketHeader)];

    memcpy(packet, &header, sizeof(header));
    memcpy(
        packet + sizeof(header),
        draftMessage.c_str(),
        draftMessage.length()
    );

    int state = radio.transmit(
        packet,
        packetSize
    );

    if (state == RADIOLIB_ERR_NONE) {
        statusMessage = "Sent";
        updateDisplay();

        radio.startReceive();
        return true;
    }

    statusMessage = "TX ERR";
    updateDisplay();
    radio.startReceive();
    return false;
}

// led and buzzer

constexpr uint16_t DOT_MS = 100;
constexpr uint16_t DASH_MS = 300;
constexpr uint16_t SYMBOL_GAP_MS = 100;
constexpr uint16_t LETTER_GAP_MS = 300;

struct MorseStep {
    bool outputOn;
    uint16_t duration;
};

MorseStep morseSteps[512];
uint16_t morseStepCount = 0;
uint16_t morseStepIndex = 0;
uint32_t morseStepTime = 0;
bool morseActive = false;

const char* getMorseCode(char character) {
    character = toupper(character);
// morse code mapping, its what google said, so it must be right
    switch (character) {
        case 'A': return ".-";
        case 'B': return "-...";
        case 'C': return "-.-.";
        case 'D': return "-..";
        case 'E': return ".";
        case 'F': return "..-.";
        case 'G': return "--.";
        case 'H': return "....";
        case 'I': return "..";
        case 'J': return ".---";
        case 'K': return "-.-";
        case 'L': return ".-..";
        case 'M': return "--";
        case 'N': return "-.";
        case 'O': return "---";
        case 'P': return ".--.";
        case 'Q': return "--.-";
        case 'R': return ".-.";
        case 'S': return "...";
        case 'T': return "-";
        case 'U': return "..-";
        case 'V': return "...-";
        case 'W': return ".--";
        case 'X': return "-..-";
        case 'Y': return "-.--";
        case 'Z': return "--..";
        case '0': return "-----";
        case '1': return ".----";
        case '2': return "..---";
        case '3': return "...--";
        case '4': return "....-";
        case '5': return ".....";
        case '6': return "-....";
        case '7': return "--...";
        case '8': return "---..";
        case '9': return "----.";
        default: return "";
    }
}

void setFeedback(bool enabled) {
    digitalWrite(LED_PIN, enabled ? HIGH : LOW);

    if (enabled) {
        tone(PIN_BUZZER, 1000);
    } else {
        noTone(PIN_BUZZER);
    }
}

void addMorseStep(bool enabled, uint16_t duration) {
    if (morseStepCount >= 512) {
        return;
    }

    morseSteps[morseStepCount].outputOn = enabled;
    morseSteps[morseStepCount].duration = duration;
    morseStepCount++;
}
void startMorse(String text) {
    morseStepCount = 0;

    for (uint16_t i = 0; i < text.length(); i++) {
        char character = text.charAt(i);
        const char* code = getMorseCode(character);

        if (code == nullptr || code[0] == '\0') {
            continue;
        }

        for (uint16_t j = 0; code[j] != '\0'; j++) {
            if (code[j] == '.') {
                addMorseStep(true, DOT_MS);
                addMorseStep(false, SYMBOL_GAP_MS);
            } else {
                addMorseStep(true, DASH_MS);
                addMorseStep(false, SYMBOL_GAP_MS);
            }
        }

        addMorseStep(false, LETTER_GAP_MS);
    }

    morseStepIndex = 0;
    morseActive = morseStepCount > 0;
    morseStepTime = millis();

    if (morseActive) {
        setFeedback(morseSteps[0].outputOn);
    }
}

void updateMorse() {
    if (!morseActive) {
        setFeedback(false);
        return;
    }

    if (morseStepIndex >= morseStepCount) {
        morseActive = false;
        setFeedback(false);
        return;
    }

    if (millis() - morseStepTime
        >= morseSteps[morseStepIndex].duration) {
        morseStepIndex++;
        morseStepTime = millis();

        if (morseStepIndex < morseStepCount) {
            setFeedback(
                morseSteps[morseStepIndex].outputOn
            );
        } else {
            morseActive = false;
            setFeedback(false);
        }
    }
}
// radio receive


volatile bool packetAvailable = false;

void radioInterrupt() {
    packetAvailable = true;
}

void setupRadio() {
    radioSPI.begin();

    ConfigLoRa_t config;
    config.frequency = RADIOLIB_UNIT_MEGA(RADIO_FREQUENCY_MHZ);
    config.bandwidth = RADIOLIB_UNIT_KILO(RADIO_BANDWIDTH_KHZ);
    config.spreadingFactor = RADIO_SPREADING_FACTOR;
    config.codingRate = RADIO_CODING_RATE;
    config.syncWord = RADIO_SYNC_WORD;
    config.power = RADIO_OUTPUT_POWER;
    config.preambleLength = RADIO_PREAMBLE_LENGTH;

    int state = radio.begin(config);

    if (state != RADIOLIB_ERR_NONE) {
        statusMessage = "Radio ERR";
        updateDisplay();
        return;
    }

    radio.setRxBoostedGainMode(true);

    radio.setDio1Action(radioInterrupt);

    state = radio.startReceive();

    if (state == RADIOLIB_ERR_NONE) {
        statusMessage = "Ready";
    } else {
        statusMessage = "RX ERR";
    }

    updateDisplay();
}

void handleReceivedPacket() {
    packetAvailable = false;

    uint8_t packet[
        sizeof(LoRaPacketHeader) + MAX_MESSAGE_LENGTH
    ];

    int state = radio.readData(
        packet,
        sizeof(packet)
    );

    if (state != RADIOLIB_ERR_NONE) {
        radio.startReceive();
        return;
    }

    size_t packetSize = radio.getPacketLength();

    if (packetSize < sizeof(LoRaPacketHeader)) {
        radio.startReceive();
        return;
    }

    LoRaPacketHeader header;
    memcpy(&header, packet, sizeof(header));

    if (header.magic[0] != 'L'
        || header.magic[1] != 'R'
        || header.version != 1
        || header.destination != 0
        && header.destination != DEVICE_ID) {
        radio.startReceive();
        return;
    }

    if (header.length == 0
        || header.length > MAX_MESSAGE_LENGTH
        || packetSize != sizeof(header) + header.length) {
        radio.startReceive();
        return;
    }

    if (hasReceivedPacket
        && header.source == lastReceivedSource
        && header.sequence == lastReceivedSequence) {
        radio.startReceive();
        return;
    }

    lastReceivedSource = header.source;
    lastReceivedSequence = header.sequence;
    hasReceivedPacket = true;

    char text[MAX_MESSAGE_LENGTH + 1];
    memcpy(
        text,
        packet + sizeof(header),
        header.length
    );
    text[header.length] = '\0';

    receivedMessage = String(text);

    statusMessage = "Received";
    updateDisplay();
    startMorse(receivedMessage);

    radio.startReceive();
}
// setup and loop

void setup() {
    pinMode(LED_PIN, OUTPUT);
    pinMode(PIN_BUZZER, OUTPUT);

    digitalWrite(LED_PIN, LOW);
    noTone(PIN_BUZZER);

    initializeOLED();

    for (uint8_t i = 0; i < BUTTON_COUNT; i++) {
        initializeButton(buttons[i], BUTTON_PINS[i]);
    }

    initializeButton(sendButton, PIN_BUTTON_SEND);

    draftMessage = "";
    receivedMessage = "";

    setupRadio();
}

void loop() {
    buttonLoop();
    updateMorse();

    if (packetAvailable) {
        handleReceivedPacket();
    }

    delay(5);
}
