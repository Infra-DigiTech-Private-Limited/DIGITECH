#include <SPI.h>
#include <LoRa.h>
// RA-02 Connections
#define SS 10
#define RST 9
#define DIO0 2
const int button = 7;//This is the pin of Push button switch.
int led = A5;//This glows when the switch is pressed.
int led1 = A0;
void setup() { 
  Serial.begin(9600);
   LoRa.setPins(SS, RST, DIO0);
  pinMode(led , OUTPUT);
  pinMode(led1 , OUTPUT);
  pinMode(7, INPUT_PULLUP);
   digitalWrite(led1 ,HIGH);
  while (!Serial);
  Serial.println("LoRa Sender");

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
}

void loop() {
 
if (digitalRead(7) == LOW) { 
  // send packet
  LoRa.beginPacket();
  LoRa.print("PANIC:FLOOR-01");//Change this to the preffered number.
  digitalWrite(led ,HIGH);
  delay(100);
  LoRa.endPacket();
}
else{
digitalWrite(led ,LOW);
   
}


}
