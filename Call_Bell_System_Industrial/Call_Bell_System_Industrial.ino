#include <WiFi.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <RCSwitch.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <ESPmDNS.h>
#include <DNSServer.h>
constexpr uint8_t REMOTES_TO_PAIR = 9;//Change here for no of calling units

// Pairing order determines mapping:
// Remote 1 -> GPIO 4, Remote 2 -> GPIO 5, Remote 3 -> GPIO 6, etc.
constexpr uint8_t LED_PINS[] = {4, 5, 6, 7, 15, 16, 8, 10, 11, 12, 13, 14};
constexpr uint8_t MAX_REMOTES = sizeof(LED_PINS) / sizeof(LED_PINS[0]);
static_assert(REMOTES_TO_PAIR <= MAX_REMOTES,
              "REMOTES_TO_PAIR exceeds LED_PINS count");

constexpr uint8_t RF_RECEIVE_PIN = 2;
constexpr uint8_t BUZZER_PIN = 9;
constexpr uint8_t BUZZER_ACTIVE_LEVEL = HIGH;
constexpr uint8_t BUZZER_IDLE_LEVEL = LOW;

constexpr char AP_NAME[] = "Digitech-Call-Bell-System";
constexpr char AP_PASSWORD[] = "DIGITECH";
constexpr char LOCAL_HOSTNAME[] = "digitechcallsystem";
constexpr uint8_t POWER_LED_PIN = 18;
constexpr uint8_t COMMON_RESET_PIN = 17;
constexpr uint8_t COMMON_RESET_ACTIVE_LEVEL = LOW;
constexpr uint32_t RESET_DEBOUNCE_MS = 40;

constexpr uint8_t EV1527_DATA_BITS = 4;

constexpr uint32_t RELEASE_GAP_MS = 120;
constexpr bool RF_DEBUG_LOG = false;
constexpr uint32_t LED_BLINK_INTERVAL_MS = 350;
constexpr uint32_t SHORT_BEEP_MS = 180;
constexpr uint32_t ALERT_BUZZER_ON_MS = 450;
constexpr uint32_t ALERT_BUZZER_OFF_MS = 550;
enum RemoteMode : uint8_t { MODE_OFF = 0, MODE_ON = 1, MODE_ALARM = 2 };

struct RemoteRecord {
  bool used = false;
  uint32_t address = 0;
  uint32_t buttonCode[3] = {0, 0, 0};
  RemoteMode mode = MODE_OFF;
  uint32_t queueOrder = 0;
};

RemoteRecord remotes[MAX_REMOTES];
Preferences preferences;
RCSwitch rfReceiver;
AsyncWebServer server(80);
DNSServer dnsServer;
bool pairingActive = false;
bool pairingWaitingForRelease = false;
bool pairingIsReplacement = false;
int8_t pairingSlot = -1;
uint8_t pairingStep = 0;
uint32_t pairingAddress = 0;
uint32_t pairingCodes[3] = {0, 0, 0};
String pairingMessage = "System ready.";

uint32_t lastRfActivityAt = 0;
uint32_t lastNormalCode = 0;
bool normalCodeHeld = false;
uint32_t shortBeepUntil = 0;
uint32_t nextQueueOrder = 1;

bool resetButtonRawState = HIGH;
bool resetButtonStableState = HIGH;
uint32_t resetButtonChangedAt = 0;

String prefKey(const char *prefix, uint8_t slot) {
  return String(prefix) + String(slot);
}

void saveRemote(uint8_t slot) {
  preferences.putBool(prefKey("u", slot).c_str(), remotes[slot].used);
  preferences.putUInt(prefKey("a", slot).c_str(), remotes[slot].address);
  preferences.putUInt(prefKey("x", slot).c_str(), remotes[slot].buttonCode[0]);
  preferences.putUInt(prefKey("y", slot).c_str(), remotes[slot].buttonCode[1]);
  preferences.putUInt(prefKey("z", slot).c_str(), remotes[slot].buttonCode[2]);
  preferences.putUChar(prefKey("m", slot).c_str(),
                       static_cast<uint8_t>(remotes[slot].mode));
  preferences.putUInt(prefKey("q", slot).c_str(), remotes[slot].queueOrder);
}

void clearRemote(uint8_t slot) {
  if (slot >= MAX_REMOTES) return;
  remotes[slot] = RemoteRecord{};
  digitalWrite(LED_PINS[slot], LOW);
  saveRemote(slot);
}

void loadRemotes() {
  for (uint8_t i = 0; i < MAX_REMOTES; i++) {
    remotes[i].used = preferences.getBool(prefKey("u", i).c_str(), false);
    remotes[i].address = preferences.getUInt(prefKey("a", i).c_str(), 0);
    remotes[i].buttonCode[0] = preferences.getUInt(prefKey("x", i).c_str(), 0);
    remotes[i].buttonCode[1] = preferences.getUInt(prefKey("y", i).c_str(), 0);
    remotes[i].buttonCode[2] = preferences.getUInt(prefKey("z", i).c_str(), 0);

    const uint8_t savedMode =
        preferences.getUChar(prefKey("m", i).c_str(), MODE_OFF);
    remotes[i].mode =
        (savedMode <= MODE_ALARM) ? static_cast<RemoteMode>(savedMode) : MODE_OFF;
    remotes[i].queueOrder = preferences.getUInt(prefKey("q", i).c_str(), 0);

    if (remotes[i].used &&
        (remotes[i].address == 0 || remotes[i].buttonCode[0] == 0 ||
         remotes[i].buttonCode[1] == 0 || remotes[i].buttonCode[2] == 0)) {
      clearRemote(i);
    }
  }

  nextQueueOrder = preferences.getUInt("nextQ", 1);
  if (nextQueueOrder == 0) nextQueueOrder = 1;
  for (uint8_t i = 0; i < REMOTES_TO_PAIR; i++) {
    if (remotes[i].used && remotes[i].mode != MODE_OFF && remotes[i].queueOrder == 0) {
      remotes[i].queueOrder = nextQueueOrder++;
      saveRemote(i);
    }
  }
  preferences.putUInt("nextQ", nextQueueOrder);
}

uint8_t pairedRemoteCount() {
  uint8_t count = 0;
  for (uint8_t i = 0; i < REMOTES_TO_PAIR; i++) {
    if (remotes[i].used) count++;
  }
  return count;
}

int8_t firstEmptySlot() {
  for (uint8_t i = 0; i < REMOTES_TO_PAIR; i++) {
    if (!remotes[i].used) return static_cast<int8_t>(i);
  }
  return -1;
}

int8_t findRemoteByAddress(uint32_t address) {
  for (uint8_t i = 0; i < REMOTES_TO_PAIR; i++) {
    if (remotes[i].used && remotes[i].address == address) {
      return static_cast<int8_t>(i);
    }
  }
  return -1;
}

uint32_t extractAddress(uint32_t code) {
  return code >> EV1527_DATA_BITS;
}

String addressToHex(uint32_t address) {
  char text[16];
  snprintf(text, sizeof(text), "0x%05lX", static_cast<unsigned long>(address));
  return String(text);
}

String jsonEscape(const String &input) {
  String out;
  out.reserve(input.length() + 16);
  for (size_t i = 0; i < input.length(); i++) {
    const char c = input.charAt(i);
    if (c == '\\' || c == '"') {
      out += '\\';
      out += c;
    } else if (c == '\n') {
      out += "\\n";
    } else if (c == '\r') {
      out += "\\r";
    } else {
      out += c;
    }
  }
  return out;
}

const char *modeName(RemoteMode mode) {
  if (mode == MODE_ON) return "ON";
  if (mode == MODE_ALARM) return "ALARM";
  return "OFF";
}

bool anyRemoteInAlarm() {
  for (uint8_t i = 0; i < REMOTES_TO_PAIR; i++) {
    if (remotes[i].used && remotes[i].mode == MODE_ALARM) return true;
  }
  return false;
}

void requestShortBeep(uint32_t durationMs = SHORT_BEEP_MS) {
  shortBeepUntil = millis() + durationMs;
}


void saveRemoteMode(uint8_t slot) {
  if (slot >= REMOTES_TO_PAIR || !remotes[slot].used) return;
  preferences.putUChar(prefKey("m", slot).c_str(),
                       static_cast<uint8_t>(remotes[slot].mode));
  preferences.putUInt(prefKey("q", slot).c_str(), remotes[slot].queueOrder);
}

void resetNextQueuedCall() {
  int8_t oldestSlot = -1;
  uint32_t oldestOrder = UINT32_MAX;

  for (uint8_t i = 0; i < REMOTES_TO_PAIR; i++) {
    if (!remotes[i].used || remotes[i].mode == MODE_OFF) continue;

    const uint32_t order = remotes[i].queueOrder;
    if (oldestSlot < 0 || order < oldestOrder) {
      oldestSlot = static_cast<int8_t>(i);
      oldestOrder = order;
    }
  }

  if (oldestSlot < 0) {
    Serial.println("COMMON RESET: queue is empty");
    return;
  }

  remotes[oldestSlot].mode = MODE_OFF;
  remotes[oldestSlot].queueOrder = 0;
  saveRemote(oldestSlot);
  requestShortBeep(300);
  Serial.printf("COMMON RESET: Calling Unit %u cleared from queue\n", oldestSlot + 1);
}

void updateCommonResetButton() {
  const bool rawState = digitalRead(COMMON_RESET_PIN);

  if (rawState != resetButtonRawState) {
    resetButtonRawState = rawState;
    resetButtonChangedAt = millis();
  }

  if ((millis() - resetButtonChangedAt) < RESET_DEBOUNCE_MS) return;
  if (resetButtonStableState == resetButtonRawState) return;

  resetButtonStableState = resetButtonRawState;

  if (resetButtonStableState == COMMON_RESET_ACTIVE_LEVEL) {
    resetNextQueuedCall();
  }
}

void updateOutputs() {
  const bool blinkOn = ((millis() / LED_BLINK_INTERVAL_MS) % 2U) == 0U;

  for (uint8_t i = 0; i < REMOTES_TO_PAIR; i++) {
    bool ledOn = false;
    if (remotes[i].used) {
      if (remotes[i].mode == MODE_ON) ledOn = true;
      if (remotes[i].mode == MODE_ALARM) ledOn = blinkOn;
    }
    digitalWrite(LED_PINS[i], ledOn ? HIGH : LOW);
  }

  const bool shortBeepActive =
      static_cast<int32_t>(shortBeepUntil - millis()) > 0;

  const uint32_t alertCycleMs = ALERT_BUZZER_ON_MS + ALERT_BUZZER_OFF_MS;
  const bool intermittentAlertOn =
      anyRemoteInAlarm() && ((millis() % alertCycleMs) < ALERT_BUZZER_ON_MS);

  const bool buzzerOn = shortBeepActive || intermittentAlertOn;
  digitalWrite(BUZZER_PIN, buzzerOn ? BUZZER_ACTIVE_LEVEL
                                   : BUZZER_IDLE_LEVEL);
}

void clearPairingCapture() {
  pairingStep = 0;
  pairingAddress = 0;
  pairingCodes[0] = pairingCodes[1] = pairingCodes[2] = 0;
  pairingWaitingForRelease = false;
}

void stopPairing(const String &message) {
  pairingActive = false;
  pairingIsReplacement = false;
  pairingSlot = -1;
  clearPairingCapture();
  pairingMessage = message;
  lastNormalCode = 0;
  normalCodeHeld = false;
}

bool beginPairing(int requestedSlot, bool replacement) {
  if (pairingActive) {
    pairingMessage = "Complete or cancel the current unit setup first.";
    return false;
  }

  int slot = requestedSlot;
  if (!replacement) slot = firstEmptySlot();

  if (slot < 0 || slot >= REMOTES_TO_PAIR) {
    pairingMessage = replacement ? "Invalid calling unit selection."
                                 : "All calling unit positions are already configured.";
    return false;
  }

  if (replacement && !remotes[slot].used) {
    pairingMessage = "This position is not configured. Use Add Calling Unit instead.";
    return false;
  }

  pairingActive = true;
  pairingIsReplacement = replacement;
  pairingSlot = static_cast<int8_t>(slot);
  clearPairingCapture();

  pairingMessage = String(replacement ? "Replacing" : "Registering") +
                   " Calling Unit " + String(slot + 1) +
                   ": press Button 1 once.";
  return true;
}

void completePairing() {
  RemoteRecord &record = remotes[pairingSlot];
  record.used = true;
  record.address = pairingAddress;
  record.buttonCode[0] = pairingCodes[0];
  record.buttonCode[1] = pairingCodes[1];
  record.buttonCode[2] = pairingCodes[2];
  record.mode = MODE_OFF;
  record.queueOrder = 0;
  saveRemote(pairingSlot);

  const String action = pairingIsReplacement ? "replaced" : "registered";
  const String message = "Calling Unit " + String(pairingSlot + 1) +
                         " was " + action + " successfully.";
  requestShortBeep(300);
  stopPairing(message);
}

void processPairingCode(uint32_t code) {
  if (!pairingActive || pairingWaitingForRelease) return;

  const uint32_t address = extractAddress(code);
  if (address == 0) {
    pairingMessage = "The button was not recognized. Release it and try again.";
    pairingWaitingForRelease = true;
    return;
  }

  for (uint8_t i = 0; i < pairingStep; i++) {
    if (pairingCodes[i] == code) {
      pairingMessage = "The same button was detected again. Release it, then press Button " +
                       String(pairingStep + 1) + ".";
      pairingWaitingForRelease = true;
      return;
    }
  }

  if (pairingStep == 0) {
    const int8_t existing = findRemoteByAddress(address);
    if (existing >= 0 && existing != pairingSlot) {
      pairingMessage = "This calling unit is already assigned as Calling Unit " +
                       String(existing + 1) + ". Use a different calling unit.";
      pairingWaitingForRelease = true;
      return;
    }
    pairingAddress = address;
  } else if (address != pairingAddress) {
    pairingMessage = "Use all three buttons on the same calling unit. Release and press Button " +
                     String(pairingStep + 1) + " again.";
    pairingWaitingForRelease = true;
    return;
  }

  pairingCodes[pairingStep] = code;
  pairingStep++;
  pairingWaitingForRelease = true;

  if (pairingStep == 3) {
    completePairing();
  } else {
    pairingMessage = "Button " + String(pairingStep) +
                     " saved. Release it, then press Button " +
                     String(pairingStep + 1) + " once.";
  }
}

void updateReleaseDetection() {
  if (millis() - lastRfActivityAt < RELEASE_GAP_MS) return;

  if (pairingActive && pairingWaitingForRelease) {
    pairingWaitingForRelease = false;
  }
  if (!pairingActive && normalCodeHeld) {
    normalCodeHeld = false;
    lastNormalCode = 0;
  }
}

void processNormalCode(uint32_t code) {
  for (uint8_t i = 0; i < REMOTES_TO_PAIR; i++) {
    if (!remotes[i].used) continue;

    if (code == remotes[i].buttonCode[0]) {
 
      if (remotes[i].mode == MODE_OFF) {
        remotes[i].queueOrder = nextQueueOrder++;
        if (nextQueueOrder == 0) nextQueueOrder = 1;
        preferences.putUInt("nextQ", nextQueueOrder);
      }
      remotes[i].mode = MODE_ON;
      saveRemote(i);
      requestShortBeep();
      Serial.printf("Calling Unit %u Button 1: CALL\n", i + 1);
      return;
    }

    if (code == remotes[i].buttonCode[1]) {
      if (remotes[i].mode == MODE_ON) {
        remotes[i].mode = MODE_ALARM;
        saveRemote(i);
        Serial.printf("Calling Unit %u Button 2: INTERMITTENT ALERT\n", i + 1);
      } else {
        Serial.printf("Calling Unit %u Button 2 ignored; Button 1 required\n", i + 1);
      }
      return;
    }

    if (code == remotes[i].buttonCode[2]) {
      remotes[i].mode = MODE_OFF;
      remotes[i].queueOrder = 0;
      saveRemote(i);
      requestShortBeep();
      Serial.printf("Calling Unit %u Button 3: RESET\n", i + 1);
      return;
    }
  }
}

void readRf() {
  if (!rfReceiver.available()) return;

  const uint32_t code = rfReceiver.getReceivedValue();
  const uint8_t bits = rfReceiver.getReceivedBitlength();
  const uint8_t protocol = rfReceiver.getReceivedProtocol();
  rfReceiver.resetAvailable();

  if (code == 0) return;
  lastRfActivityAt = millis();

  if (RF_DEBUG_LOG) {
    Serial.printf("RF=%lu bits=%u protocol=%u address=%s\n",
                  static_cast<unsigned long>(code), bits, protocol,
                  addressToHex(extractAddress(code)).c_str());
  }

  if (pairingActive) {
    processPairingCode(code);
    return;
  }

  if (normalCodeHeld && code == lastNormalCode) return;

  lastNormalCode = code;
  normalCodeHeld = true;
  processNormalCode(code);
}

String publicStateName(RemoteMode mode) {
  if (mode == MODE_ON) return "CALL";
  if (mode == MODE_ALARM) return "ALERT";
  return "READY";
}

String buildStatusJson() {
  String json;
  json.reserve(1200);
  json += F("{\"paired\":");
  json += String(pairedRemoteCount());
  json += F(",\"required\":");
  json += String(REMOTES_TO_PAIR);
  json += F(",\"pairing\":");
  json += pairingActive ? F("true") : F("false");
  json += F(",\"message\":\"");
  json += jsonEscape(pairingMessage);
  json += F("\",\"units\":[");

  for (uint8_t i = 0; i < REMOTES_TO_PAIR; i++) {
    if (i) json += ',';
    json += F("{\"slot\":");
    json += String(i);
    json += F(",\"configured\":");
    json += remotes[i].used ? F("true") : F("false");
    json += F(",\"state\":\"");
    json += remotes[i].used ? publicStateName(remotes[i].mode) : String("UNCONFIGURED");
    json += F("\"}");
  }
  json += F("]}");
  return json;
}

void sendText(AsyncWebServerRequest *request, int status, const String &text) {
  AsyncWebServerResponse *response = request->beginResponse(status, "text/plain", text);
  response->addHeader("Cache-Control", "no-store");
  request->send(response);
}

void configureWebServer() {
  server.on("/api/status", HTTP_GET, [](AsyncWebServerRequest *request) {
    AsyncWebServerResponse *response =
        request->beginResponse(200, "application/json", buildStatusJson());
    response->addHeader("Cache-Control", "no-store, no-cache, must-revalidate");
    response->addHeader("Pragma", "no-cache");
    response->addHeader("Access-Control-Allow-Origin", "*");
    request->send(response);
  });

  server.on("/api/pair/add", HTTP_POST, [](AsyncWebServerRequest *request) {
    const bool ok = beginPairing(-1, false);
    sendText(request, ok ? 200 : 409, pairingMessage);
  });

  server.on("/api/pair/replace", HTTP_POST, [](AsyncWebServerRequest *request) {
    if (!request->hasParam("slot")) {
      sendText(request, 400, "Missing slot parameter.");
      return;
    }
    const int slot = request->getParam("slot")->value().toInt();
    const bool ok = beginPairing(slot, true);
    sendText(request, ok ? 200 : 409, pairingMessage);
  });

  server.on("/api/pair/cancel", HTTP_POST, [](AsyncWebServerRequest *request) {
    stopPairing("Calling unit setup cancelled.");
    sendText(request, 200, pairingMessage);
  });

  server.on("/api/remote/delete", HTTP_POST, [](AsyncWebServerRequest *request) {
    if (!request->hasParam("slot")) {
      sendText(request, 400, "Missing slot parameter.");
      return;
    }
    const int slot = request->getParam("slot")->value().toInt();
    if (slot < 0 || slot >= REMOTES_TO_PAIR) {
      sendText(request, 400, "Invalid slot parameter.");
      return;
    }
    if (pairingActive && pairingSlot == slot) stopPairing("Calling unit setup cancelled.");
    clearRemote(static_cast<uint8_t>(slot));
    pairingMessage = "Calling Unit " + String(slot + 1) + " removed.";
    sendText(request, 200, pairingMessage);
  });

  server.on("/api/remote/delete-all", HTTP_POST,
            [](AsyncWebServerRequest *request) {
    stopPairing("All calling units removed.");
    for (uint8_t i = 0; i < REMOTES_TO_PAIR; i++) clearRemote(i);
    sendText(request, 200, pairingMessage);
  });

  server.on("/health", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(200, "text/plain", "OK");
  });

  auto sendPortal = [](AsyncWebServerRequest *request) {
    request->redirect("http://192.168.4.1/");
  };
  server.on("/generate_204", HTTP_GET, sendPortal);
  server.on("/gen_204", HTTP_GET, sendPortal);
  server.on("/hotspot-detect.html", HTTP_GET, sendPortal);
  server.on("/library/test/success.html", HTTP_GET, sendPortal);
  server.on("/connecttest.txt", HTTP_GET, sendPortal);
  server.on("/ncsi.txt", HTTP_GET, sendPortal);
  server.on("/fwlink", HTTP_GET, sendPortal);

  server.serveStatic("/", LittleFS, "/").setDefaultFile("index.html");

  server.onNotFound([](AsyncWebServerRequest *request) {
    request->redirect("http://192.168.4.1/");
  });

  server.begin();
}

void setup() {
  Serial.begin(115200);
  delay(200);

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, BUZZER_IDLE_LEVEL);

  pinMode(COMMON_RESET_PIN, INPUT_PULLUP);
  resetButtonRawState = digitalRead(COMMON_RESET_PIN);
  resetButtonStableState = resetButtonRawState;
  resetButtonChangedAt = millis();

  pinMode(POWER_LED_PIN, OUTPUT);
  digitalWrite(POWER_LED_PIN, HIGH);

  for (uint8_t i = 0; i < MAX_REMOTES; i++) {
    pinMode(LED_PINS[i], OUTPUT);
    digitalWrite(LED_PINS[i], LOW);
  }

  preferences.begin("ev1527", false);
  loadRemotes();

  if (!LittleFS.begin(true)) {
    Serial.println("LittleFS mount failed");
  }

  pinMode(RF_RECEIVE_PIN, INPUT);
  rfReceiver.enableReceive(digitalPinToInterrupt(RF_RECEIVE_PIN));

  WiFi.mode(WIFI_AP);
  WiFi.setSleep(false);
  if (!WiFi.softAP(AP_NAME, AP_PASSWORD)) {
    Serial.println("Access point creation failed");
  }

  dnsServer.start(53, "*", WiFi.softAPIP());

  if (MDNS.begin(LOCAL_HOSTNAME)) {
    MDNS.addService("http", "tcp", 80);
    Serial.println("mDNS started successfully");
  } else {
    Serial.println("mDNS startup failed; use the access-point IP address");
  }

  configureWebServer();

  Serial.println("\nCall Bell System ready");
  Serial.printf("Wi-Fi: %s\n", AP_NAME);
  Serial.printf("Open: http://%s.local\n", LOCAL_HOSTNAME);
  Serial.printf("Fallback: http://%s\n", WiFi.softAPIP().toString().c_str());
  Serial.printf("Configured slots: %u\n", REMOTES_TO_PAIR);
  for (uint8_t i = 0; i < REMOTES_TO_PAIR; i++) {
    Serial.printf("Remote %u -> LED GPIO %u\n", i + 1, LED_PINS[i]);
  }
}

void loop() {
  dnsServer.processNextRequest();
  readRf();
  updateCommonResetButton();
  updateReleaseDetection();
  updateOutputs();
  delay(1);
}