#include <SPI.h>
#include <LoRa.h>
#include <EEPROM.h>

#define SS 10
#define RST 9
#define DIO0 2


const bool BATTERY_OPERATED = true;//false = power , true = battery.

const int button1 = 7;  // Call button
const int button2 = 6;  // Reset button
const int button3 = 8;  // Emergency button
const int stled = A0;   // Sticker LED
const int doorind = A1; // Door indicator

const char CALL_MSG[]      = "(AA5555AAA555)";
const char RESET_MSG[]     = "(AA5555AA555A)";
const char EMERGENCY_MSG[] = "(AA5555AA5A55)";

const unsigned long DEBOUNCE_MS = 50;
const unsigned long BLINK_MS = 300;
const int SEND_REPEAT_COUNT = 3;
const int SEND_REPEAT_DELAY_MS = 80;

const int EEPROM_ARM_ADDR = 0;
const byte EEPROM_ARMED_VALUE = 0xA5;

bool blinkMode = false;
bool button3Armed = false;   // Button 3 is allowed only after Button 1 is pressed

bool lastButton1Reading = HIGH;
bool lastButton2Reading = HIGH;
bool lastButton3Reading = HIGH;
bool stableButton1State = HIGH;
bool stableButton2State = HIGH;
bool stableButton3State = HIGH;

unsigned long lastButton1Change = 0;
unsigned long lastButton2Change = 0;
unsigned long lastButton3Change = 0;
unsigned long lastBlinkTime = 0;
bool blinkLedState = LOW;

void saveArmState(bool armed) {
  if (!BATTERY_OPERATED) return;

  byte newValue = armed ? EEPROM_ARMED_VALUE : 0x00;
  if (EEPROM.read(EEPROM_ARM_ADDR) != newValue) {
    EEPROM.update(EEPROM_ARM_ADDR, newValue);
  }
}

bool loadArmState() {
  if (!BATTERY_OPERATED) return false;
  return EEPROM.read(EEPROM_ARM_ADDR) == EEPROM_ARMED_VALUE;
}

void sendLoRaThreeTimes(const char *message) {
  for (int i = 0; i < SEND_REPEAT_COUNT; i++) {
    LoRa.beginPacket();
    LoRa.print(message);
    LoRa.endPacket();
    delay(SEND_REPEAT_DELAY_MS);
  }
}

bool buttonPressedEdge(int pin, bool &lastReading, bool &stableState, unsigned long &lastChangeTime) {
  bool reading = digitalRead(pin);

  if (reading != lastReading) {
    lastChangeTime = millis();
    lastReading = reading;
  }

  if ((millis() - lastChangeTime) > DEBOUNCE_MS) {
    if (reading != stableState) {
      stableState = reading;
      if (stableState == LOW) {
        return true;
      }
    }
  }

  return false;
}

bool anyButtonPressedNow() {
  return digitalRead(button1) == LOW || digitalRead(button2) == LOW || digitalRead(button3) == LOW;
}

void setup() {
  Serial.begin(9600);

  pinMode(stled, OUTPUT);
  pinMode(doorind, OUTPUT);
  pinMode(button1, INPUT_PULLUP);
  pinMode(button2, INPUT_PULLUP);
  pinMode(button3, INPUT_PULLUP);

  if (BATTERY_OPERATED) {
    digitalWrite(stled, HIGH);
    digitalWrite(doorind, LOW);
    button3Armed = loadArmState();
  } else {
    digitalWrite(stled, LOW);
    digitalWrite(doorind, LOW);
  }

  LoRa.setPins(SS, RST, DIO0);

  if (!LoRa.begin(433E6)) {
    Serial.println("LoRa init failed!");
    while (1) {
      delay(1000);
    }
  }

  LoRa.setSyncWord(0xF3);
  LoRa.setSpreadingFactor(7);
  LoRa.setSignalBandwidth(125E3);
  LoRa.setCodingRate4(5);

  Serial.println("LoRa init successful");
}

void loop() {
  if (BATTERY_OPERATED) {

    digitalWrite(stled, anyButtonPressedNow() ? HIGH : LOW);
  }

  if (buttonPressedEdge(button1, lastButton1Reading, stableButton1State, lastButton1Change)) {
    sendLoRaThreeTimes(CALL_MSG);

    button3Armed = true;  
    saveArmState(true);   

    if (!BATTERY_OPERATED) {
      blinkMode = false;
      digitalWrite(stled, HIGH);
      digitalWrite(doorind, HIGH);
    }
  }

  if (buttonPressedEdge(button2, lastButton2Reading, stableButton2State, lastButton2Change)) {
    sendLoRaThreeTimes(RESET_MSG);

    button3Armed = false; 
    saveArmState(false);

    if (!BATTERY_OPERATED) {
      blinkMode = false;
      digitalWrite(stled, LOW);
      digitalWrite(doorind, LOW);
    }
  }

  if (buttonPressedEdge(button3, lastButton3Reading, stableButton3State, lastButton3Change)) {
    if (button3Armed) {
      sendLoRaThreeTimes(EMERGENCY_MSG);

      if (!BATTERY_OPERATED) {
        blinkMode = true;
      }
    } else {
      Serial.println("Button 3 ignored: press Button 1 first");
    }
  }


  if (!BATTERY_OPERATED && blinkMode && (millis() - lastBlinkTime >= BLINK_MS)) {
    lastBlinkTime = millis();
    blinkLedState = !blinkLedState;
    digitalWrite(stled, blinkLedState);
    digitalWrite(doorind, blinkLedState);
  }
}
