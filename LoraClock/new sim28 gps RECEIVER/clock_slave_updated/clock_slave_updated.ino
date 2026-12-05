#include <SPI.h>
#include <LoRa.h>
int led = A1;
//unsigned long lastReceiveModeReset = 0;
void setup() {
  delay(3000);
  Serial.begin(9600);
  LoRa.setSyncWord(0xF3);
  delay(400);
  ///lastReceiveModeReset = millis(); 
  pinMode(led ,OUTPUT);
  while (!Serial);
  if (!LoRa.begin(433E6)) {
    Serial.println("Starting LoRa failed!");
    while (1);
  }
  Serial.print("Lora started");
}
void loop() {
  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    String recieved = "";
    while (LoRa.available()) {
      recieved += (char)LoRa.read();
    }
    Serial.println(recieved);
 //    LoRa.receive();
 //   lastReceiveModeReset = millis();
  
   int First = recieved.indexOf(',');   
   int seomd = recieved.indexOf(',',First + 1);
   if(First != -1 && seomd != -1){
      char status = recieved.charAt(seomd +1);
      if(status == 'A'){
        analogWrite(led,255);
    delay(200);
    analogWrite(led,0);
      }
      else {
       analogWrite(led,0);
      } 
   }
  } 
}
    
 
    
   
  
  

