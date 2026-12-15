#include <SPI.h>
#include <LoRa.h>
int led = A1;   
void setup() {
  Serial.begin(9600);
  LoRa.setSyncWord(0xF3);
  pinMode(led, OUTPUT);
  if (!LoRa.begin(433E6)) {
      Serial.print("LoRa failed");
    while(1);   
  }
  Serial.print("LoRa started");
}
void loop() {
  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    line.trim();

    if (line.startsWith("$GPRMC")) {
      String customSentence = buildFixedGPRMC(line);

      if (customSentence.length() > 0) {
        LoRa.beginPacket();
        LoRa.print(customSentence);
        Serial.println(customSentence);
        LoRa.print("\n");
        LoRa.endPacket();
      }
    }
  }
}

String buildFixedGPRMC(String gprmc) {
  int starIdx = gprmc.indexOf('*');
  if (starIdx == -1) return "";

  String body = gprmc.substring(1, starIdx);

  String fields[20];
  int fieldIndex = 0;
  int last = 0;

  
  for (int i = 0; i < body.length(); i++) {
    if (body[i] == ',') {
      fields[fieldIndex++] = body.substring(last, i);
      last = i + 1;
    }
  }
  fields[fieldIndex++] = body.substring(last);
  if (fieldIndex < 3) return "";
 if (fields[2] == "A") {
    analogWrite(led, 255);
        delay(200);
        analogWrite(led, 0);

  }
  String time = fields[1];
  String date = fields[8];
  String Gps = fields[2];
  String sentence =
    "GPRGC," + time +","+ Gps +",1256.272906,N,07732.432343,E,0.31,68.71," + date + ",,,A,V";
  String checksum = calculateChecksum(sentence);
  return "$" + sentence + "*" + checksum;
}
String calculateChecksum(String sentence) {
  byte cs = 0;
  for (unsigned int i = 0; i < sentence.length(); i++) {
    cs ^= sentence[i];
  }
  String hex = String(cs, HEX);
  hex.toUpperCase();
  if (hex.length() < 2) hex = "0" + hex;
  return hex;
}
