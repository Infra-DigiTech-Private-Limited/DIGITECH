#include <WiFi.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <RCSwitch.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <ESPmDNS.h>
#include <DNSServer.h>

constexpr uint8_t REMOTES_TO_PAIR = 100;  // Maximum 100 calling units
constexpr uint16_t MAX_REMOTES = 100;
static_assert(REMOTES_TO_PAIR <= MAX_REMOTES, "REMOTES_TO_PAIR exceeds storage capacity");

constexpr uint8_t RF_RECEIVE_PIN = 2;

constexpr char AP_NAME[] = "DT-NCS02";
constexpr char AP_PASSWORD[] = "DIGITECH";
constexpr char LOCAL_HOSTNAME[] = "digitechncssystem";

constexpr uint8_t EV1527_DATA_BITS = 4;

// Remote slot 0 uses SERIES 001, slot 1 uses SERIES 002, and so on.
constexpr uint32_t SERIAL_OUTPUT_BAUD = 2400;
constexpr uint8_t SERIAL_REPEAT_COUNT = 3;
constexpr uint16_t SERIAL_REPEAT_GAP_MS = 20;

enum SerialButtonCode : uint8_t {
  SERIAL_CALL = 0,
  SERIAL_EMERGENCY = 1,
  SERIAL_RESET = 2
};

constexpr uint32_t RELEASE_GAP_MS = 120;
constexpr bool RF_DEBUG_LOG = false;

// =========================== DATA MODEL ===========================
struct RemoteRecord {
  bool used = false;
  uint32_t address = 0;
  uint32_t buttonCode[3] = {0, 0, 0};
};

RemoteRecord remotes[MAX_REMOTES];
Preferences preferences;
RCSwitch rfReceiver;
AsyncWebServer server(80);
DNSServer dnsServer;

// =========================== PAIRING STATE ===========================
bool pairingActive = false;
bool pairingWaitingForRelease = false;
bool pairingIsReplacement = false;
int16_t pairingSlot = -1;
uint8_t pairingStep = 0;
uint32_t pairingAddress = 0;
uint32_t pairingCodes[3] = {0, 0, 0};
String pairingMessage = "System ready.";

uint32_t lastRfActivityAt = 0;
uint32_t lastNormalCode = 0;
bool normalCodeHeld = false;

// =========================== STORAGE ===========================
// Store the complete remote table as a single NVS blob.
// This avoids consuming 5 separate NVS keys per remote (over 1200 keys for
// many remotes), which can exhaust the Preferences/NVS partition.
constexpr uint32_t STORAGE_MAGIC = 0x4E435331UL; // "NCS1"
constexpr uint16_t STORAGE_VERSION = 1;

struct StoredRemoteRecord {
  uint8_t used;
  uint32_t address;
  uint32_t buttonCode[3];
};

struct StoredRemoteTable {
  uint32_t magic;
  uint16_t version;
  uint16_t count;
  StoredRemoteRecord records[MAX_REMOTES];
};

StoredRemoteTable storageBuffer{};

String legacyPrefKey(const char *prefix, uint16_t slot) {
  return String(prefix) + String(slot);
}

bool saveAllRemotes() {
  storageBuffer = StoredRemoteTable{};
  storageBuffer.magic = STORAGE_MAGIC;
  storageBuffer.version = STORAGE_VERSION;
  storageBuffer.count = MAX_REMOTES;

  for (uint16_t i = 0; i < MAX_REMOTES; i++) {
    storageBuffer.records[i].used = remotes[i].used ? 1 : 0;
    storageBuffer.records[i].address = remotes[i].address;
    storageBuffer.records[i].buttonCode[0] = remotes[i].buttonCode[0];
    storageBuffer.records[i].buttonCode[1] = remotes[i].buttonCode[1];
    storageBuffer.records[i].buttonCode[2] = remotes[i].buttonCode[2];
  }

  const size_t expected = sizeof(storageBuffer);
  const size_t written = preferences.putBytes("remoteTable", &storageBuffer, expected);
  if (written != expected) {
    Serial.printf("ERROR: remote memory save failed (%u/%u bytes)\n",
                  static_cast<unsigned>(written),
                  static_cast<unsigned>(expected));
    return false;
  }
  return true;
}

void saveRemote(uint16_t slot) {
  if (slot >= MAX_REMOTES) return;
  saveAllRemotes();
}

void clearRemote(uint16_t slot) {
  if (slot >= MAX_REMOTES) return;
  remotes[slot] = RemoteRecord{};
  saveAllRemotes();
}

void loadRemotes() {
  for (uint16_t i = 0; i < MAX_REMOTES; i++) {
    remotes[i] = RemoteRecord{};
  }

  const size_t storedSize = preferences.getBytesLength("remoteTable");
  if (storedSize != sizeof(StoredRemoteTable)) {
    // One-time migration from the older 5-keys-per-remote format.
    uint16_t migrated = 0;
    for (uint16_t i = 0; i < MAX_REMOTES; i++) {
      const bool used = preferences.getBool(legacyPrefKey("u", i).c_str(), false);
      const uint32_t address = preferences.getUInt(legacyPrefKey("a", i).c_str(), 0);
      const uint32_t b0 = preferences.getUInt(legacyPrefKey("x", i).c_str(), 0);
      const uint32_t b1 = preferences.getUInt(legacyPrefKey("y", i).c_str(), 0);
      const uint32_t b2 = preferences.getUInt(legacyPrefKey("z", i).c_str(), 0);

      if (used && address != 0 && b0 != 0 && b1 != 0 && b2 != 0) {
        remotes[i].used = true;
        remotes[i].address = address;
        remotes[i].buttonCode[0] = b0;
        remotes[i].buttonCode[1] = b1;
        remotes[i].buttonCode[2] = b2;
        migrated++;
      }
    }

    // Remove the old key-heavy layout so enough NVS space is available.
    preferences.clear();
    if (saveAllRemotes()) {
      Serial.printf("Migrated %u calling units to compact memory.\n", migrated);
    } else {
      Serial.println("ERROR: failed to initialize compact remote memory.");
    }
    return;
  }

  const size_t read = preferences.getBytes("remoteTable", &storageBuffer, sizeof(storageBuffer));
  if (read != sizeof(storageBuffer) ||
      storageBuffer.magic != STORAGE_MAGIC ||
      storageBuffer.version != STORAGE_VERSION ||
      storageBuffer.count != MAX_REMOTES) {
    Serial.println("Remote memory is invalid; starting with empty remote table.");
    return;
  }

  uint16_t loaded = 0;
  for (uint16_t i = 0; i < MAX_REMOTES; i++) {
    const StoredRemoteRecord &src = storageBuffer.records[i];
    const bool valid = src.used && src.address != 0 &&
                       src.buttonCode[0] != 0 &&
                       src.buttonCode[1] != 0 &&
                       src.buttonCode[2] != 0;

    if (!valid) continue;

    remotes[i].used = true;
    remotes[i].address = src.address;
    remotes[i].buttonCode[0] = src.buttonCode[0];
    remotes[i].buttonCode[1] = src.buttonCode[1];
    remotes[i].buttonCode[2] = src.buttonCode[2];
    loaded++;
  }

  Serial.printf("Loaded %u calling units from memory.\n", loaded);
}

// =========================== HELPERS ===========================
uint16_t pairedRemoteCount() {
  uint16_t count = 0;
  for (uint16_t i = 0; i < REMOTES_TO_PAIR; i++) {
    if (remotes[i].used) count++;
  }
  return count;
}

int16_t firstEmptySlot() {
  for (uint16_t i = 0; i < REMOTES_TO_PAIR; i++) {
    if (!remotes[i].used) return static_cast<int16_t>(i);
  }
  return -1;
}

int16_t findRemoteByAddress(uint32_t address) {
  for (uint16_t i = 0; i < REMOTES_TO_PAIR; i++) {
    if (remotes[i].used && remotes[i].address == address) {
      return static_cast<int16_t>(i);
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

// Build one 6-byte frame from the attached 256-series code table without
// storing a large lookup table in RAM/flash. The sequence exactly follows:
// SERIES 001 = AA 55 55 AA ..., SERIES 256 = 55 AA AA 55 ...
void buildSerialFrame(uint16_t serialNumber, SerialButtonCode button,
                      uint8_t frame[6]) {
  if (serialNumber < 1) serialNumber = 1;
  if (serialNumber > 256) serialNumber = 256;

  const uint16_t n = serialNumber - 1;
  const uint8_t highOrderMap[4] = {0xAA, 0xA5, 0x5A, 0x55};
  const uint8_t lowOrderMap[4] = {0x55, 0x5A, 0xA5, 0xAA};

  frame[0] = highOrderMap[(n / 16U) % 4U];
  frame[1] = lowOrderMap[(n / 4U) % 4U];
  frame[2] = lowOrderMap[n % 4U];
  frame[3] = highOrderMap[(n / 64U) % 4U];

  switch (button) {
    case SERIAL_CALL:
      frame[4] = 0xA5;
      frame[5] = 0x55;
      break;
    case SERIAL_EMERGENCY:
      frame[4] = 0x5A;
      frame[5] = 0x55;
      break;
    case SERIAL_RESET:
    default:
      frame[4] = 0x55;
      frame[5] = 0x5A;
      break;
  }
}

void printSerialFrameThreeTimes(uint8_t remoteSlot,
                                SerialButtonCode button) {
  uint8_t frame[6];
  buildSerialFrame(static_cast<uint16_t>(remoteSlot) + 1U, button, frame);

  for (uint8_t repeat = 0; repeat < SERIAL_REPEAT_COUNT; repeat++) {
    Serial.print('(');
    for (uint8_t i = 0; i < sizeof(frame); i++) {
      if (frame[i] < 0x10) Serial.print('0');
      Serial.print(frame[i], HEX);
    }
    Serial.println(')');
    if (repeat + 1U < SERIAL_REPEAT_COUNT) delay(SERIAL_REPEAT_GAP_MS);
  }
}


// =========================== PAIRING ===========================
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
  pairingSlot = static_cast<int16_t>(slot);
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
  saveRemote(pairingSlot);

  const String action = pairingIsReplacement ? "replaced" : "registered";
  const String message = "Calling Unit " + String(pairingSlot + 1) +
                         " was " + action + " successfully.";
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
    const int16_t existing = findRemoteByAddress(address);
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

// =========================== NORMAL RF OPERATION ===========================
void processNormalCode(uint32_t code) {
  for (uint16_t i = 0; i < REMOTES_TO_PAIR; i++) {
    if (!remotes[i].used) continue;

    if (code == remotes[i].buttonCode[0]) {
      printSerialFrameThreeTimes(i, SERIAL_CALL);
      return;
    }

    if (code == remotes[i].buttonCode[1]) {
      printSerialFrameThreeTimes(i, SERIAL_EMERGENCY);
      return;
    }

    if (code == remotes[i].buttonCode[2]) {
      printSerialFrameThreeTimes(i, SERIAL_RESET);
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

  // Ignore only repeated frames from the button currently being held.
  // A different button code is handled immediately without waiting for
  // RELEASE_GAP_MS, keeping the RF receiver responsive at all times.
  if (normalCodeHeld && code == lastNormalCode) return;

  lastNormalCode = code;
  normalCodeHeld = true;
  processNormalCode(code);
}

// =========================== ASYNC WEB API ===========================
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

  for (uint16_t i = 0; i < REMOTES_TO_PAIR; i++) {
    if (i) json += ',';
    json += F("{\"slot\":");
    json += String(i);
    json += F(",\"configured\":");
    json += remotes[i].used ? F("true") : F("false");
    json += F(",\"state\":\"");
    json += remotes[i].used ? String("READY") : String("UNCONFIGURED");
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
    clearRemote(static_cast<uint16_t>(slot));
    pairingMessage = "Calling Unit " + String(slot + 1) + " removed.";
    sendText(request, 200, pairingMessage);
  });

  server.on("/api/remote/delete-all", HTTP_POST,
            [](AsyncWebServerRequest *request) {
    stopPairing("All calling units removed.");
    for (uint16_t i = 0; i < REMOTES_TO_PAIR; i++) remotes[i] = RemoteRecord{};
    saveAllRemotes();
    sendText(request, 200, pairingMessage);
  });

  server.on("/health", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(200, "text/plain", "OK");
  });

  // Captive portal detection endpoints used by Android, iOS and Windows.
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

  // Unknown browser requests are sent to the setup page instead of a 404.
  server.onNotFound([](AsyncWebServerRequest *request) {
    request->redirect("http://192.168.4.1/");
  });

  server.begin();
}

// =========================== SETUP / LOOP ===========================
void setup() {
  Serial.begin(SERIAL_OUTPUT_BAUD);
  delay(200);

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

  // Local DNS/captive-portal DNS: any entered domain resolves to this unit
  // while the phone or computer is connected to the Call Bell Wi-Fi.
  dnsServer.start(53, "*", WiFi.softAPIP());

  // mDNS host names must be supplied without .local. Use lower-case for
  // maximum compatibility: http://digitechcallsystem.local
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
}

void loop() {
  dnsServer.processNextRequest();
  readRf();
  updateReleaseDetection();
  delay(1);
}