/*
 Basic ESP8266 MQTT example

 This sketch demonstrates the capabilities of the pubsub library in combination
 with the ESP8266 board/library.

 It connects to an MQTT server then:
  - publishes "hello world" to the topic "outTopic" every two seconds
  - subscribes to the topic "inTopic", printing out any messages
    it receives. NB - it assumes the received payloads are strings not binary
  - If the first character of the topic "inTopic" is an 1, switch ON the ESP Led,
    else switch it off

 It will reconnect to the server if the connection is lost using a blocking
 reconnect function. See the 'mqtt_reconnect_nonblocking' example for how to
 achieve the same result without blocking the main loop.
 To install the ESP8266 board, (using Arduino 1.6.4+):
  - Add the following 3rd party board manager under "File -> Preferences -> Additional Boards Manager URLs":
       http://arduino.esp8266.com/stable/package_esp8266com_index.json
  - Open the "Tools -> Board -> Board Manager" and click install for the ESP8266"
  - Select your ESP8266 in "Tools -> Board"

*/

#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

// Update these with values suitable for your network.

const char* ssid = "MANGALURU";
const char* password = "DIGITECH";
const char* mqtt_server = "192.168.0.200";
const char* userName = "cu4";
const char* Name = "Caller";
const int number = 4;
WiFiClient espClient;

PubSubClient client(espClient);
long lastMsg = 0;
char msg[50];
int value = 0;

void setup() {
  
  Serial.begin(2400);
  Serial.print("(DISC       )");
//  Serial.print("xmppDz");
  setup_wifi();
  Serial.print("(CONT       )");
  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);
}

void setup_wifi() {

  delay(10);
  // We start by connecting to a WiFi network
  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print("(DISC       )");
  }

  Serial.println("");
  Serial.println("WiFi connected");
  Serial.println("IP address: ");
  Serial.println(WiFi.localIP());
}

void callback(char* topic, byte* payload, unsigned int length) {
  StaticJsonBuffer<1024> jsonBuffer;
  Serial.println("process");
  JsonObject &tempRoot = jsonBuffer.parseObject(payload);
  String pending  = tempRoot["pending"];
  String prev = tempRoot["previous"];
  Serial.print("(P");
  if(pending.length()<3){
    Serial.print(0);  
  }
  if(pending.length()<2){
    Serial.print(0);
  }
  Serial.print(pending);
  Serial.print(" ");
  Serial.print(prev);
  int remaining = 6-prev.length();
  for(int i=0;i<remaining;i++){
    Serial.print(" ");  
  }
  Serial.print(")");
}

void reconnect() {
  // Loop until we're reconnected
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    // Attempt to connect
    if (client.connect(userName)) {
      Serial.println("connected");
      // Once connected, publish an announcement...
      String registerString="";
      registerString+="{\"name\":\"";
      registerString+=Name;
      registerString+=number;
      registerString+="\"," ;
      registerString+="\"number\":";
      registerString+=number;
      registerString+=",\"type\":1,\"spec1\":\"calling unit\",\"spec2\":\"calling with keypad and missing tokens\"}";
      char buffer[150];
      registerString.toCharArray(buffer,150);
      client.publish("Register", buffer);
      // ... and resubscribe
      String subs = "";
      subs+=userName;
      subs+="/pending";
      client.subscribe(subs.c_str());
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      // Wait 5 seconds before retrying
      delay(5000);
    }
  }
}
int processFlag=0;
String message="";
void processJSON(){
//  StaticJsonBuffer<1024> jsonBuffer;
//  Serial.println("process");
//  JsonObject &tempRoot = jsonBuffer.parseObject(message);
Serial.println("process json function");
Serial.println(message);
  String topic = "",fullTopic="callingUnit";
  String out="";
  Serial.println("debug 1");
  if(message=="****"){
    topic = "nextCall";
    out = "{\"type\":3}";
    Serial.println("debug if");
  }
  else if(message=="####"){
    topic = "repeatCall";
    out = "{\"type\":5}";
    Serial.println("debug else if");
  }
  else{
    topic="randomCall";
    out+="{\"type\":4,\"token\":"; 
    out+=message.toInt();
    out+="}";
  }
  Serial.println("debug 2");
  fullTopic+="/";
  fullTopic+=userName;
  fullTopic+="/";
  fullTopic+=topic;
  fullTopic+="/";
  fullTopic+=number;
  Serial.println(fullTopic);
   Serial.println(out);
  client.publish(fullTopic.c_str(),out.c_str());
}
void processMessage(){
  char x= Serial.read();  
  if(x=='('){
     processFlag=1;
  }
  else if(x==')'){
    processFlag=0;  
    Serial.println(message);
    processJSON();
    message="";
  }
  else if(processFlag==1){
    message+=(const char)x;  
  }
}
void loop() {
  if(WiFi.status() != WL_CONNECTED){
    Serial.print("(DISC       )");
    setup_wifi();  
    Serial.print("(CONT       )");
  }
  
  if (!client.connected()) {
    Serial.print("(DISC       )");
    reconnect();
    Serial.print("(CONT       )");
  }
  client.loop();

  if(Serial.available())
    processMessage();
}
