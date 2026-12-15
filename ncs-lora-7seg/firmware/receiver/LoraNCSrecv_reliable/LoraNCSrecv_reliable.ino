#include <SPI.h>
#include <LoRa.h>

#define SS   10
#define RST  9
#define DIO0 2

#define MAX_MSG_LEN 80

unsigned long lastReceiveModeReset = 0;

void setup() {
  Serial.begin(2400);

  // Do NOT use while(!Serial); on UNO/Nano
  delay(1000);

  LoRa.setPins(SS, RST, DIO0);

  if (!LoRa.begin(433E6)) {
    Serial.println("LoRa failed");
    while (1) {
      delay(1000);
    }
  }

  LoRa.setSyncWord(0xF3);
  LoRa.setSpreadingFactor(7);
  LoRa.setSignalBandwidth(125E3);
  LoRa.setCodingRate4(5);

  LoRa.receive();
  lastReceiveModeReset = millis();
}

void loop() {
  int packetSize = LoRa.parsePacket();

  if (packetSize > 0) {
    char msg[MAX_MSG_LEN];
    int index = 0;

    while (LoRa.available()) {
      char c = (char)LoRa.read();
      if (index < MAX_MSG_LEN - 1) {
        msg[index++] = c;
      }
    }

    msg[index] = '\0';
Serial.println(msg);
delay(120);

Serial.println(msg);
delay(120);

Serial.println(msg);

    // Return LoRa module to receive mode
    LoRa.receive();
    lastReceiveModeReset = millis();
  }

  // Safety: refresh receive mode every 5 seconds
  if (millis() - lastReceiveModeReset > 5000) {
    LoRa.receive();
    lastReceiveModeReset = millis();
  }
}
