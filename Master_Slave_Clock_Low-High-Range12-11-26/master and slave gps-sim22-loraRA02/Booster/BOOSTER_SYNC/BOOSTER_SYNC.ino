/*
  GPS CLOCK LORA BOOSTER - SYNC VERSION - Arduino Uno/Nano + RA-02

  Same as BOOSTER_FINAL, plus: both LEDs now blink at the common SYNC instant
  (NET_ACT_DELAY_MS after the master started sending), the same moment the slave
  clocks act and blink. So master-side, every booster and every slave blink together
  once per minute.

  Packet format unchanged: "HHMMSS\r\n". SS = elapsed time in 10 ms units.

  >>> SET A DIFFERENT BOOSTER_ID (0,1,2,3) IN EACH BOOSTER BEFORE UPLOADING <<<
  >>> MASTER must use FIRE_BEFORE_00_MS = 1559.0 (NET_ACT_DELAY_MS = 700) <<<
*/

#include <SPI.h>
#include <LoRa.h>
#include <math.h>

#define BOOSTER_ID      3       // 0, 1, 2 or 3 (unique for every booster)

#define LORA_SS     10
#define LORA_RST    9
#define LORA_DIO0   2

#define RX_LED      A0
#define TX_LED      A1

#define LORA_FREQ       433E6
#define LORA_SYNCWORD   0xF3
#define LORA_TX_POWER   17
#define LORA_SF         7
#define LORA_BW         125E3
#define LORA_CR_DENOM   5

#define PACKET_BYTES    8

#define NET_ACT_DELAY_MS 700UL   // must be the same as in CLOCK_RX_SYNC.ino

const unsigned long UNIT_US         = 10000UL;
const unsigned long TURN_BASE_US    = 10000UL;
const unsigned long SLOT_US         = 50000UL;
const unsigned long LATENCY_TRIM_US = 600UL;
const unsigned long DEDUPE_MS       = 30000UL;

const unsigned long LED_DURATION = 675;

unsigned long rxLedStart = 0;
unsigned long txLedStart = 0;
bool rxLedActive = false;
bool txLedActive = false;

unsigned long hopUnits = 0;
unsigned long hopDelayUs = 0;

// sync-blink scheduling
bool syncArmed = false;
unsigned long syncBaseUs = 0;
unsigned long syncDelayUs = 0;

struct SeenKey {
  uint16_t key;
  unsigned long ms;
  bool used;
};

SeenKey seen[8];
uint8_t seenNext = 0;

void blinkRX() {
  digitalWrite(RX_LED, HIGH);
  rxLedStart = millis();
  rxLedActive = true;
}

void blinkTX() {
  digitalWrite(TX_LED, HIGH);
  txLedStart = millis();
  txLedActive = true;
}

void updateLEDs() {
  if (rxLedActive && millis() - rxLedStart >= LED_DURATION) {
    digitalWrite(RX_LED, LOW);
    rxLedActive = false;
  }
  if (txLedActive && millis() - txLedStart >= LED_DURATION) {
    digitalWrite(TX_LED, LOW);
    txLedActive = false;
  }
}

void serviceSyncLed() {
  if (syncArmed && (unsigned long)(micros() - syncBaseUs) >= syncDelayUs) {
    syncArmed = false;
    blinkRX();
    blinkTX();
  }
}

unsigned long airtimeUs(uint8_t payloadLen) {
  float tsym = (float)(1UL << LORA_SF) / (float)LORA_BW * 1000000.0f;
  float de = (tsym > 16000.0f) ? 1.0f : 0.0f;
  float num = 8.0f * payloadLen - 4.0f * LORA_SF + 28.0f + 16.0f;
  float den = 4.0f * (LORA_SF - 2.0f * de);
  float nPayload = 8.0f + ceilf(num / den) * (float)LORA_CR_DENOM;
  return (unsigned long)((12.25f + nPayload) * tsym);
}

bool validTimePacket(const char *msg) {
  for (int i = 0; i < 6; i++) {
    if (msg[i] < '0' || msg[i] > '9') return false;
  }
  int hour   = (msg[0] - '0') * 10 + (msg[1] - '0');
  int minute = (msg[2] - '0') * 10 + (msg[3] - '0');
  int second = (msg[4] - '0') * 10 + (msg[5] - '0');
  return hour <= 23 && minute <= 59 && second <= 59;
}

uint16_t keyOf(const char *msg) {
  return (uint16_t)((msg[0] - '0') * 1000 + (msg[1] - '0') * 100 +
                    (msg[2] - '0') * 10 + (msg[3] - '0'));
}

bool alreadySeen(uint16_t key) {
  unsigned long now = millis();
  for (uint8_t i = 0; i < 8; i++) {
    if (seen[i].used && seen[i].key == key &&
        (unsigned long)(now - seen[i].ms) < DEDUPE_MS) {
      return true;
    }
  }
  return false;
}

void rememberKey(uint16_t key) {
  seen[seenNext].key = key;
  seen[seenNext].ms = millis();
  seen[seenNext].used = true;
  seenNext = (seenNext + 1) & 7;
}

void setup() {
  pinMode(RX_LED, OUTPUT);
  pinMode(TX_LED, OUTPUT);
  digitalWrite(RX_LED, LOW);
  digitalWrite(TX_LED, LOW);

  Serial.begin(9600);
  Serial.println();
  Serial.println("GPS CLOCK LORA BOOSTER (SYNC)");

  unsigned long air = airtimeUs(PACKET_BYTES);
  hopUnits = (air + TURN_BASE_US + UNIT_US - 1UL) / UNIT_US
             + (unsigned long)BOOSTER_ID * (SLOT_US / UNIT_US);
  hopDelayUs = hopUnits * UNIT_US - air;

  Serial.print("BOOSTER ID: ");
  Serial.println(BOOSTER_ID);
  Serial.print("ADDS (x10ms): ");
  Serial.println(hopUnits);

  LoRa.setPins(LORA_SS, LORA_RST, LORA_DIO0);

  if (!LoRa.begin(LORA_FREQ)) {
    Serial.println("LORA INITIALIZATION FAILED");
    while (1) {
      digitalWrite(RX_LED, HIGH);
      digitalWrite(TX_LED, HIGH);
      delay(250);
      digitalWrite(RX_LED, LOW);
      digitalWrite(TX_LED, LOW);
      delay(250);
    }
  }

  // Settings AFTER begin() (begin() resets the radio).
  LoRa.setSyncWord(LORA_SYNCWORD);
  LoRa.setTxPower(LORA_TX_POWER);
  LoRa.setSpreadingFactor(LORA_SF);
  LoRa.setSignalBandwidth(LORA_BW);
  LoRa.setCodingRate4(LORA_CR_DENOM);
  LoRa.setPreambleLength(8);
  LoRa.enableCrc();

  LoRa.receive();

  Serial.println("BOOSTER READY");
}

void loop() {
  updateLEDs();
  serviceSyncLed();

  int packetSize = LoRa.parsePacket();

  if (packetSize > 0) {
    unsigned long rxEndUs = micros();
    int rssi = LoRa.packetRssi();

    char msg[7];
    int index = 0;
    bool overflow = false;

    while (LoRa.available()) {
      char c = (char)LoRa.read();
      if (c == '\r' || c == '\n') continue;
      if (index < 6) {
        msg[index++] = c;
      } else {
        overflow = true;
      }
    }
    msg[index] = '\0';

    if (!overflow && index == 6 && validTimePacket(msg)) {

      uint16_t key = keyOf(msg);

      if (alreadySeen(key)) {
        Serial.print("DUPLICATE IGNORED: ");
        Serial.println(msg);
        LoRa.receive();
        return;
      }

      rememberKey(key);

      unsigned long unitsIn = (unsigned long)((msg[4] - '0') * 10 + (msg[5] - '0'));

      // Schedule the common sync blink (same instant as the slave clocks act).
      unsigned long endedAtUs = unitsIn * UNIT_US + airtimeUs(PACKET_BYTES);
      unsigned long actAtUs = NET_ACT_DELAY_MS * 1000UL;
      syncDelayUs = (actAtUs > endedAtUs) ? (actAtUs - endedAtUs) : 0UL;
      syncBaseUs = rxEndUs;
      syncArmed = true;

      unsigned long unitsOut = unitsIn + hopUnits;

      if (unitsOut > 59UL) {
        Serial.println("PATH TOO LONG - NOT FORWARDED");
        LoRa.receive();
        return;
      }

      char out[7];
      out[0] = msg[0];
      out[1] = msg[1];
      out[2] = msg[2];
      out[3] = msg[3];
      out[4] = (char)('0' + (unitsOut / 10UL));
      out[5] = (char)('0' + (unitsOut % 10UL));
      out[6] = '\0';

      LoRa.idle();
      LoRa.beginPacket();
      LoRa.write((const uint8_t *)out, 6);
      LoRa.write('\r');
      LoRa.write('\n');

      unsigned long waitUs = (hopDelayUs > LATENCY_TRIM_US) ? (hopDelayUs - LATENCY_TRIM_US) : 0UL;

      while ((unsigned long)(micros() - rxEndUs) < waitUs) {
      }

      int txStatus = LoRa.endPacket();    // blocks until sent

      LoRa.receive();

      Serial.print("RX: ");
      Serial.print(msg);
      Serial.print(" | RSSI: ");
      Serial.println(rssi);

      if (txStatus == 1) {
        Serial.print("TX: ");
        Serial.println(out);
      } else {
        Serial.println("TX FAILED");
      }

    } else {
      Serial.println("INVALID CLOCK PACKET");
      LoRa.receive();
    }
  }
}
