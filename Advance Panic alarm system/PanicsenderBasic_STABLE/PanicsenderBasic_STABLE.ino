//Working panic alarm transmitter.
#include <SPI.h>
#include <LoRa.h>

#define SS 10
#define RST 9
#define DIO0 2

const int call = 7;
const int led = A0;
const int led1 = A5;

#define DEVICE_NAME "FLOOR-01"//change the device name here

#define HEARTBEAT_MIN_MS 20000UL
#define HEARTBEAT_JITTER_MS 15000UL

#define PANIC_REPEAT_COUNT 2
#define PANIC_REPEAT_GAP_MIN_MS 700UL
#define PANIC_REPEAT_GAP_JITTER_MS 900UL
#define BUTTON_DEBOUNCE_MS 40UL

unsigned long nextHeartbeatTime = 0;
unsigned long nextPanicRepeatTime = 0;
int panicRepeatsLeft = 0;

bool lastStableButtonState = HIGH;
bool lastRawButtonState = HIGH;
unsigned long lastDebounceTime = 0;

void setup() {
  Serial.begin(9600);

  LoRa.setPins(SS, RST, DIO0);

  pinMode(led, OUTPUT);
  pinMode(led1, OUTPUT);
  pinMode(call, INPUT_PULLUP);

  digitalWrite(led, LOW);
  digitalWrite(led1, HIGH);

  if (!LoRa.begin(433E6)) {
    Serial.println("Starting LoRa failed!");
    while (1);
  }

  LoRa.setSyncWord(0xF3);
  LoRa.setTxPower(20);
  LoRa.setSpreadingFactor(12);
  LoRa.setSignalBandwidth(125E3);
  LoRa.setCodingRate4(8);
  LoRa.setPreambleLength(12);
  LoRa.enableCrc();
 delay(788);
  randomSeed(analogRead(A2) ^ micros());

  sendLoRaMessage("ONLINE:" DEVICE_NAME);
  delay(random(500, 1300));
  sendLoRaMessage("ONLINE:" DEVICE_NAME);

  scheduleNextHeartbeat();
}

void loop() {
  handleButton();
  handleHeartbeat();
  handlePanicRepeats();
}

void handleButton() {
  bool rawState = digitalRead(call);

  if (rawState != lastRawButtonState) {
    lastDebounceTime = millis();
    lastRawButtonState = rawState;
  }

  if ((millis() - lastDebounceTime) >= BUTTON_DEBOUNCE_MS) {
    if (rawState != lastStableButtonState) {
      lastStableButtonState = rawState;

      if (lastStableButtonState == LOW) {
        digitalWrite(led, HIGH);
        startPanicTransmission();
      } else {
        digitalWrite(led, LOW);
      }
    }
  }
}

void startPanicTransmission() {
  sendLoRaMessage("PANIC:" DEVICE_NAME);
  panicRepeatsLeft = PANIC_REPEAT_COUNT - 1;
  scheduleNextPanicRepeat();

  scheduleNextHeartbeat();
}

void handlePanicRepeats() {
  if (panicRepeatsLeft <= 0) return;
  if (millis() - nextPanicRepeatTime < 0x80000000UL) {
    sendLoRaMessage("PANIC:" DEVICE_NAME);
    panicRepeatsLeft--;
    scheduleNextPanicRepeat();
  }
}

void scheduleNextPanicRepeat() {
  nextPanicRepeatTime = millis() + PANIC_REPEAT_GAP_MIN_MS + random(PANIC_REPEAT_GAP_JITTER_MS);
}

void handleHeartbeat() {
  if (millis() - nextHeartbeatTime < 0x80000000UL) {
    sendLoRaMessage("HEARTBEAT:" DEVICE_NAME);
    scheduleNextHeartbeat();
  }
}

void scheduleNextHeartbeat() {
  nextHeartbeatTime = millis() + HEARTBEAT_MIN_MS + random(HEARTBEAT_JITTER_MS);
}

void sendLoRaMessage(const char *message) {
  LoRa.beginPacket();
  LoRa.print(message);
  LoRa.endPacket();

  Serial.print("Sent: ");
  Serial.println(message);
}
