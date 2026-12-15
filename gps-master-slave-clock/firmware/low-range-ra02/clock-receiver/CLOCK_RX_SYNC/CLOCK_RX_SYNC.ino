/*
  CLOCK UNIT (SLAVE) LoRa RECEIVER - SYNC VERSION - Arduino + RA-02

  Works with: STM32 master (GPS) + up to 4 boosters (BOOSTER_SYNC.ino)

  - Same external clock handshake as your old RX_lora: 'A' -> wait 'A' -> "HHMM00" + 'B'
  - Master sends "HHMM00" for the NEXT minute. Boosters add their delay into the SS digits
    (10 ms units). This clock reads SS, works out how long ago the master started sending,
    and waits until NET_ACT_DELAY_MS after that moment. So the slave directly under the
    master and a slave behind 4 boosters act at the SAME instant.
  - LED blinks at that same instant (before the handshake), so LED = sync moment on every
    slave and every booster. LED blinks even if the external clock hardware does not answer.
  - Only the first copy of each minute is used, later copies are ignored.

  >>> REQUIRED CHANGE IN MASTER (one line): FIRE_BEFORE_00_MS = 1559.0  (was 895.0) <<<
  (master starts sending at :58.441, everyone acts at :58.441 + 700 ms = :59.141,
   which is exactly the same moment as before.)

  To use with the OLD master (895.0): set NET_ACT_DELAY_MS to 0.

  If the LED blinks fast and constantly after power-on -> RA-02 not detected (check wiring/3.3V).

  Pins: NSS=10, RST=9, DIO0=2, MOSI=11, MISO=12, SCK=13, LED=A1
*/

#include <SPI.h>
#include <LoRa.h>
#include <math.h>

#define LORA_SS    10
#define LORA_RST   9
#define LORA_DIO0  2

// ---------------- NETWORK SETTINGS (same on master, boosters, clocks) ----
#define LORA_FREQ       433E6
#define LORA_SYNCWORD   0xF3
#define LORA_SF         7
#define LORA_BW         125E3
#define LORA_CR_DENOM   5
#define PACKET_BYTES    8               // "HHMMSS" + CR + LF
#define NET_ACT_DELAY_MS 700UL          // 700 = exact sync (master 1559.0), 0 = act on arrival

const unsigned long LATENCY_TRIM_US = 300UL;
const unsigned long DEDUPE_MS       = 30000UL;
const unsigned long LED_ON_MS       = 675UL;
#define SX_REG_VERSION  0x42

const int led = A1;

struct SeenKey {
  uint16_t key;
  unsigned long ms;
  bool used;
};

SeenKey seen[8];
uint8_t seenNext = 0;

unsigned long ledOffTime = 0;
bool ledActive = false;
unsigned long lastHealthCheck = 0;

uint8_t loraReg(uint8_t addr) {
  SPI.beginTransaction(SPISettings(8000000, MSBFIRST, SPI_MODE0));
  digitalWrite(LORA_SS, LOW);
  SPI.transfer(addr & 0x7F);
  uint8_t v = SPI.transfer(0x00);
  digitalWrite(LORA_SS, HIGH);
  SPI.endTransaction();
  return v;
}

unsigned long airtimeUs(uint8_t payloadLen) {
  float tsym = (float)(1UL << LORA_SF) / (float)LORA_BW * 1000000.0f;
  float de = (tsym > 16000.0f) ? 1.0f : 0.0f;
  float num = 8.0f * payloadLen - 4.0f * LORA_SF + 28.0f + 16.0f;
  float den = 4.0f * (LORA_SF - 2.0f * de);
  float nPayload = 8.0f + ceilf(num / den) * (float)LORA_CR_DENOM;
  return (unsigned long)((12.25f + nPayload) * tsym);
}

bool validTimePacket(const char *m) {
  for (int i = 0; i < 6; i++) {
    if (m[i] < '0' || m[i] > '9') return false;
  }
  int hh = (m[0] - '0') * 10 + (m[1] - '0');
  int mm = (m[2] - '0') * 10 + (m[3] - '0');
  int ss = (m[4] - '0') * 10 + (m[5] - '0');
  return hh < 24 && mm < 60 && ss < 60;
}

uint16_t keyOf(const char *m) {
  return (uint16_t)((m[0] - '0') * 1000 + (m[1] - '0') * 100 +
                    (m[2] - '0') * 10 + (m[3] - '0'));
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

void ledService() {
  if (ledActive && (long)(millis() - ledOffTime) >= 0) {
    digitalWrite(led, LOW);
    ledActive = false;
  }
}

bool initRadio() {
  LoRa.setPins(LORA_SS, LORA_RST, LORA_DIO0);

  if (!LoRa.begin(LORA_FREQ)) {
    return false;
  }

  // All settings AFTER begin() (begin() resets the radio).
  LoRa.setSyncWord(LORA_SYNCWORD);
  LoRa.setSpreadingFactor(LORA_SF);
  LoRa.setSignalBandwidth(LORA_BW);
  LoRa.setCodingRate4(LORA_CR_DENOM);
  LoRa.setPreambleLength(8);
  LoRa.enableCrc();

  LoRa.receive();
  return true;
}

void radioInitLoop() {
  while (!initRadio()) {
    digitalWrite(led, !digitalRead(led));   // fast blink = radio not found
    delay(200);
  }
  digitalWrite(led, LOW);
}

void setup() {
  delay(3000);
  Serial.begin(9600);          // Serial is ONLY for the external hardware handshake
  delay(400);
  pinMode(led, OUTPUT);
  digitalWrite(led, LOW);
  pinMode(LORA_SS, OUTPUT);
  digitalWrite(LORA_SS, HIGH);
  while (!Serial);

  SPI.begin();
  radioInitLoop();
}

void loop() {
  ledService();

  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    unsigned long rxEndUs = micros();   // packet has just finished arriving

    char msg[16];
    uint8_t index = 0;
    bool overflow = false;

    while (LoRa.available()) {
      char c = (char)LoRa.read();
      if (c == '\r' || c == '\n') continue;
      if (index < sizeof(msg) - 1) {
        msg[index++] = c;
      } else {
        overflow = true;
      }
    }
    msg[index] = '\0';

    if (!overflow && index == 6 && validTimePacket(msg)) {
      uint16_t key = keyOf(msg);

      if (!alreadySeen(key)) {
        rememberKey(key);

        // SS digits = time (10 ms units) from master TX start to the START of this copy.
        // This copy ended one airtime later. Wait for the rest until the common act time.
        unsigned long units = (unsigned long)((msg[4] - '0') * 10 + (msg[5] - '0'));
        unsigned long endedAtUs = units * 10000UL + airtimeUs(PACKET_BYTES);
        unsigned long actAtUs = NET_ACT_DELAY_MS * 1000UL;

        unsigned long waitUs = 0;
        if (actAtUs > endedAtUs) {
          waitUs = actAtUs - endedAtUs;
          waitUs = (waitUs > LATENCY_TRIM_US) ? (waitUs - LATENCY_TRIM_US) : 0UL;
        }

        while ((unsigned long)(micros() - rxEndUs) < waitUs) {
        }

        // ===== SYNC INSTANT: LED on + handshake start =====
        digitalWrite(led, HIGH);
        ledOffTime = millis() + LED_ON_MS;
        ledActive = true;

        // The external hardware always receives "HHMM00".
        msg[4] = '0';
        msg[5] = '0';

        // Step A: flush garbage
        while (Serial.available() > 0) {
          Serial.read();
        }

        // Step B: send 'A' to external hardware
        Serial.print('A');

        // Step C: wait for 'A' (2000 ms max)
        unsigned long handshakeStart = millis();
        bool ackReceived = false;

        while (millis() - handshakeStart < 2000) {
          ledService();
          if (Serial.available()) {
            if (Serial.read() == 'A') {
              ackReceived = true;
              break;
            }
          }
        }

        // Step D: send payload only if ACK received
        if (ackReceived) {
          for (size_t i = 0; i < strlen(msg); i++) {
            Serial.print(msg[i]);
          }
          Serial.println('B');
        }
      }
    }
  }

  // Radio watchdog
  if ((unsigned long)(millis() - lastHealthCheck) >= 5000UL) {
    lastHealthCheck = millis();
    if (loraReg(SX_REG_VERSION) != 0x12) {
      radioInitLoop();
    }
  }
}
