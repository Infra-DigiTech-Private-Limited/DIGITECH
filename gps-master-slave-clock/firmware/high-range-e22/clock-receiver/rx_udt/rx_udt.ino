#include <SoftwareSerial.h>

#define E22_RX   8
#define E22_TX   9
#define E22_AUX  7
#define E22_M0   6
#define E22_M1   5
const int led = A1;

SoftwareSerial E22(E22_RX, E22_TX);

const uint8_t E22_CONFIG[] = {
  0xC0, 0x00, 0x09,
  0x00, 0x00, 0x00, 0x62, 0x00, 0x12, 0x03, 0x00, 0x00
};

// Variables to handle the LED without using delay()
unsigned long ledOffTime = 0;
bool ledActive = false;

bool waitForAux(unsigned long timeoutMs = 3000) {
  unsigned long start = millis();
  while (digitalRead(E22_AUX) == LOW) {
    if (millis() - start >= timeoutMs) return false;
    delay(2);
  }
  delay(5);
  return true;
}

void setConfigMode() {
  digitalWrite(E22_M0, LOW);
  digitalWrite(E22_M1, HIGH);
  delay(20);
  waitForAux();
  delay(20);
}

void setNormalMode() {
  digitalWrite(E22_M0, LOW);
  digitalWrite(E22_M1, LOW);
  delay(20);
  waitForAux();
  delay(20);
}

bool configureE22() {
  setConfigMode();

  while (E22.available()) E22.read();

  E22.write(E22_CONFIG, sizeof(E22_CONFIG));
  E22.flush();

  unsigned long start = millis();
  uint8_t response[12];
  uint8_t count = 0;

  while (millis() - start < 1500 && count < sizeof(response)) {
    if (E22.available()) response[count++] = E22.read();
  }

  if (count != 12 || response[0] != 0xC1 || response[1] != 0x00 || response[2] != 0x09) {
    return false;
  }

  for (uint8_t i = 0; i < 9; i++) {
    if (response[i + 3] != E22_CONFIG[i + 3]) return false;
  }

  return true;
}

void setup() {
  Serial.begin(9600);
  E22.begin(9600);
  
  pinMode(led, OUTPUT);
  pinMode(E22_AUX, INPUT);
  pinMode(E22_M0, OUTPUT);
  pinMode(E22_M1, OUTPUT);

  delay(500);

  // Silently configure the E22 module
  configureE22();
  setNormalMode();
}

void loop() {
  // 1. NON-BLOCKING LED: Turns off automatically without stopping the code
  if (ledActive && (millis() >= ledOffTime)) {
    digitalWrite(led, LOW);
    ledActive = false;
  }

  static char msg[16];
  static uint8_t index = 0;

  // 2. LORA READING LOOP
  while (E22.available()) {
    char c = (char)E22.read();

    if (c == '\r') continue;

    if (c == '\n') {
      if (index > 0) {
        msg[index] = '\0'; // Null-terminate the string
        
        // ==========================================
        // BULLETPROOF HANDSHAKE
        // ==========================================
        
        // Step A: Flush out any garbage characters sitting in the buffer
        while(Serial.available() > 0) {
          Serial.read(); 
        }
        
        // Step B: Send 'A' to the external hardware
        Serial.print('A');
        
        // Step C: Wait for 'A', but WITH AN ESCAPE HATCH (2000ms max)
        unsigned long handshakeStart = millis();
        bool ackReceived = false;
        
        while (millis() - handshakeStart < 2000) { 
          if (Serial.available()) {
            if (Serial.read() == 'A') {
              ackReceived = true;
              break; // Received it! Break the loop instantly (0 delay).
            }
          }
        }

        // Step D: Only send the payload if we successfully got the 'A'
        if (ackReceived) {
          // Print individual letters with a calculated slight delay
          for (size_t i = 0; i < strlen(msg); i++) {
            Serial.print(msg[i]);
             // 70ms delay per letter
          }
          Serial.println('B');
          
          // Trigger the LED sequence
          digitalWrite(led, HIGH);
          ledOffTime = millis() + 675;
          ledActive = true;
        } 
        
        index = 0; // Reset buffer for the next message
      }
    } else if (index < sizeof(msg) - 1) {
      msg[index++] = c;
    } else {
      index = 0; // Prevent buffer overflow
    }
  }
}