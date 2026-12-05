#include <ESP8266WiFi.h>
#include <PubSubClient.h>

void callback(char*, byte*, unsigned int);
void setup_wifi();

const char* ssid        = "DTMAX5";
const char* password    = "DIGITECH";
const char* mqtt_server = "192.168.0.200";
String device = "dev01";
String type   = "A";

// ---- Anti-repeat settings (milliseconds) ----
const unsigned long ECHO_BLOCK_MS      = 3000; // ignore server msgs this long after we publish
const unsigned long DUP_BLOCK_MS       = 3000; // ignore same server msg repeated within this time
const unsigned long SERIAL_DEBOUNCE_MS = 1500; // ignore same char from unit within this time
// If your server's "repeat call" interval is shorter than DUP_BLOCK_MS,
// reduce DUP_BLOCK_MS (but keep it above the server's double-send gap).

WiFiClient espClient;
PubSubClient client(espClient);

unsigned long lastTxMs        = 0;   // last time we published a call
unsigned long lastRxMs        = 0;   // last time we forwarded a server msg to the unit
String        lastRxPayload   = "";
char          lastSerialChar  = 0;
unsigned long lastSerialMs    = 0;
unsigned long lastReconnectMs = 0;

void setup() {
  Serial.begin(2400);
  setup_wifi();
  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);
}

void setup_wifi() {
  delay(10);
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
  // Safe copy (payload is NOT null terminated)
  char buf[32];
  unsigned int n = (length < sizeof(buf) - 1) ? length : sizeof(buf) - 1;
  memcpy(buf, payload, n);
  buf[n] = '\0';
  String pld = String(buf);
  pld.trim();

  unsigned long now = millis();

  // 1) Echo of our own publish -> ignore
  if (lastTxMs != 0 && (now - lastTxMs) < ECHO_BLOCK_MS) {
    return;
  }

  // 2) Same message repeated by server in a short time -> ignore
  if (lastRxMs != 0 && pld == lastRxPayload && (now - lastRxMs) < DUP_BLOCK_MS) {
    return;
  }

  char out = 0;
  if (pld == "nurse")                         out = 'N';
  else if (pld == "reset")                    out = 'R';
  else if (pld == "emer" || pld == "emergency") out = 'E';

  if (out) {
    Serial.print(out);
    lastRxPayload = pld;
    lastRxMs = now;
  }
}

void reconnect() {
  // Non-blocking: try once every 5 seconds
  unsigned long now = millis();
  if (now - lastReconnectMs < 5000) return;
  lastReconnectMs = now;

  Serial.print("Attempting MQTT connection...");
  if (client.connect((device + type).c_str())) {
    Serial.println("connected");
    client.publish("outTopic", "hello world");
    client.subscribe(device.c_str());
  } else {
    Serial.print("failed, rc=");
    Serial.print(client.state());
    Serial.println(" try again in 5 seconds");
  }
}

void publishCall(const char* text) {
  client.publish(("call/" + device).c_str(), text);
  lastTxMs = millis();
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    setup_wifi();
  }

  if (!client.connected()) {
    reconnect();
  } else {
    client.loop();
  }

  if (Serial.available()) {
    char x = Serial.read();
    unsigned long now = millis();

    // Debounce: same char again too quickly -> ignore
    if (x == lastSerialChar && (now - lastSerialMs) < SERIAL_DEBOUNCE_MS) {
      return;
    }

    bool valid = true;
    if      (x == 'N') publishCall("nurse");
    else if (x == 'E') publishCall("emergency");
    else if (x == 'T') publishCall("toilet");
    else if (x == 'H') publishCall("house");
    else if (x == 'P') publishCall("pantry");
    else if (x == 'R') {
      client.publish(("reset/" + device).c_str(), "reset");
      lastTxMs = millis();
    }
    else valid = false;

    if (valid) {
      lastSerialChar = x;
      lastSerialMs = now;
    }
  }
}