#include <SPI.h>
#include <LoRa.h>
#define SS 10
#define RST 9
#define DIO0 2
#define LED_PIN A1
#define BUTTON_PIN 6
int LED1 = A5;
int LED = A0;
bool ledState = false;
bool lastButtonState = HIGH;

void setup() {

  Serial.begin(9600);
  LoRa.setPins(SS, RST, DIO0);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
    digitalWrite(LED_PIN, LOW);


  if (!LoRa.begin(433E6)) {
    Serial.println("LoRa init failed!");
    while (1);
  }

  Serial.println("LoRa Receiver Started");
}

void loop() {

  // Check if packet received
  int packetSize = LoRa.parsePacket();

  if (packetSize) {

    String receivedText = "";

    while (LoRa.available()) {
      receivedText += (char)LoRa.read();
    }

    // Print received data
    Serial.print("Received: ");
    Serial.println(receivedText);
    ledState = true;
    digitalWrite(LED_PIN, HIGH);

  }
  }

  // Read button
  bool currentButtonState = digitalRead(BUTTON_PIN);

  // Detect button press
  if (lastButtonState == HIGH && currentButtonState == LOW) {

    // Turn LED OFF
    ledState = false;
    digitalWrite(LED_PIN, LOW);

    Serial.println("Button Pressed - LED OFF");

    delay(200); // debounce
  }

  lastButtonState = currentButtonState;
}