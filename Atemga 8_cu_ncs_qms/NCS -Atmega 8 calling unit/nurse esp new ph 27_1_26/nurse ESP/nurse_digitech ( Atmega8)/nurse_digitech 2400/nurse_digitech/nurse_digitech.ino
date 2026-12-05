#include <ESP8266WiFi.h>
#include <PubSubClient.h>

// Update these with values suitable for your network.

void callback(char*, byte*, unsigned int);
void setup_wifi();


const char* ssid = "DTMAX1";
const char* password = "DIGITECH";
const char* mqtt_server = "192.168.0.200";
String device = "dev01";
String type = "A";
WiFiClient espClient;
PubSubClient client(espClient); 
long lastMsg = 0;
char msg[50];
int value = 0;
int txFlag = 0;

void setup() {
  // put your setup code here, to run once:
  Serial.begin(2400);
  setup_wifi();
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
    Serial.print(".");         
  }

  Serial.println("");
  Serial.println("WiFi connected");
  Serial.println("IP address: ");
  Serial.println(WiFi.localIP());
}


void callback(char* topic, byte* payload, unsigned int length) {
  // Serial.println();
  String pld = String((char*)payload);
  pld = pld.substring(0,length);
  // Serial.print("MQTT callback");
  // Serial.print("|");
  // Serial.print(pld);
  // Serial.println("|");
  if(txFlag == 0){
    if(pld=="nurse"){
      Serial.print("N");
    }
    else if(pld=="reset"){
      Serial.print("R");
    }
    else if(pld=="emer"){
      Serial.print("E");
    }
  }
  else{
    txFlag = 0;
  }
  
}

void reconnect() {
  // Loop until we're reconnected
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    // Attempt to connect
    if (client.connect((device+type).c_str())) {
      Serial.println("connected");
      // Once connected, publish an announcement...
      client.publish("outTopic", "hello world");
      // ... and resubscribe
      client.subscribe(device.c_str());
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      // Wait 5 seconds before retrying
      delay(5000);
    }
  }
}

void loop() {

  if(WiFi.status() != WL_CONNECTED){
    setup_wifi(); 
  }

  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  
  // put your main code here, to run repeatedly:
  if(Serial.available()){
    char x = Serial.read();

    if(x=='N'){
        txFlag = 1;
        client.publish(("call/"+device).c_str(), "nurse");
    }
    else if(x=='E'){
        txFlag = 1;
        client.publish(("call/"+device).c_str(), "emergency");
    }
    else if(x=='T'){
        txFlag = 1;
        client.publish(("call/"+device).c_str(), "toilet");
    }
    else if(x=='H'){
        txFlag = 1;
        client.publish(("call/"+device).c_str(), "house");
    }
    else if(x=='P'){
        txFlag = 1;
        client.publish(("call/"+device).c_str(), "pantry");
    }
    else if(x=='R'){
        txFlag = 1;
        client.publish(("reset/"+device).c_str(), msg);
    }
  }
}