
#include <Arduino.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include <DNSServer.h>
#include <ESPAsyncWebServer.h>
#include <AsyncJson.h>
#include <AsyncTCP.h>
#include <LittleFS.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <Wire.h>
#include <RTClib.h>
#include <TinyGPSPlus.h>
#include "DMD32.h"
#include <Fonts/SystemFont5x7.h>
#include <esp_arduino_version.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <time.h>
#include <math.h>
#include <esp_heap_caps.h>

#if ESP_ARDUINO_VERSION_MAJOR >= 3
  #include <esp_rom_sys.h>
  #define FAST_DELAY_US(us) esp_rom_delay_us(us)
#else
  #include <rom/ets_sys.h>
  #define FAST_DELAY_US(us) ets_delay_us(us)
#endif

// -----------------------------------------------------------------------------
// Hardware configuration
// -----------------------------------------------------------------------------
// DMD/HUB12 pins are defined by the DMD32 library's DMD32.h.
// Upstream defaults are normally nOE=15, A=16, B=17, CLK=18, SCLK=21, R=14.

#define PIN_GPS_RX       4
#define PIN_GPS_TX       -1  // RX-only GPS: module TX connects to ESP32 GPIO4
#define GPS_BAUD         9600

#define PIN_I2C_SDA      8
#define PIN_I2C_SCL      9


// Active buzzer, sounds a short pattern when a countdown reaches zero.
// GPIO11 is used because GPIO35-37 may be occupied by octal PSRAM on many
// ESP32-S3 modules and using those pins can cause random crashes.
#define PIN_BUZZER       11

#define USE_STATUS_LED   0
#define PIN_STATUS_LED   48      // Used only when USE_STATUS_LED is 1.

#define PANELS_WIDE      3
#define PANELS_HIGH      2
#define PANEL_WIDTH      32
#define PANEL_HEIGHT     16
#define CANVAS_WIDTH     (PANELS_WIDE * PANEL_WIDTH)
#define CANVAS_HEIGHT    (PANELS_HIGH * PANEL_HEIGHT)
#define BOTTOM_Y         PANEL_HEIGHT

#define DMD_SCAN_PERIOD_US 600
#define DMD_MAX_ON_US      620

// Keep disabled while testing without a connected P10 panel.
// Change to 1 after the AP and web interface are confirmed working.
#define ENABLE_DMD_REFRESH 1

#define SETTINGS_NS      "clockcfg"
#define AP_SSID           "Digitechclock"
#define AP_PASSWORD       "clock123"
#define HOSTNAME          "Digitechclock"

#define MAX_SCROLL_TEXT   127
#define MAX_COUNT_SECONDS 359999UL
#define MAX_ADMIN_PIN     16

// Bumped for this fix/enhancement pass. Surfaced in /api/status and /api/settings
// so the web UI (and support staff) can confirm which build is running.
#define FIRMWARE_VERSION  "3.6.2-days-left-rtc-only"

// -----------------------------------------------------------------------------
// Types and state
// -----------------------------------------------------------------------------
enum BottomMode : uint8_t {
  BOTTOM_OFF = 0,
  BOTTOM_COUNTDOWN = 1,
  BOTTOM_COUNTUP = 2,
  BOTTOM_DATE = 3,
  BOTTOM_SCROLL = 4,
  BOTTOM_UNUSED_5 = 5, // Reserved for compatibility; former DHT mode removed.
  BOTTOM_TIMER_BOTH = 6,
  BOTTOM_DAYS_LEFT = 7
  // NOTE: the external "Data feed" mode and its /api/data endpoint remain removed.
};

enum FontStyle : uint8_t {
  FONT_CLASSIC = 0,
  FONT_BOLD = 1,
  FONT_DIGITAL = 2,   // Seven-segment numerals; numeric contexts only.
  FONT_SHADOW = 3,    // Classic matrix with a soft drop-shadow offset.
  FONT_BIG = 4,       // Wide matrix style, vertically capped at 13 pixels.
  FONT_ELEGANT = 5    // Condensed proportional 12-pixel font for either row.
};

enum ActiveTimeSource : uint8_t {
  SOURCE_INTERNAL = 0,
  SOURCE_RTC = 1,
  SOURCE_NTP = 2,
  SOURCE_GPS = 3
};

struct Config {
  char wifiSsid[33];
  char wifiPass[65];
  char timezoneId[24];
  int16_t utcOffsetMinutes;
  bool use24h;
  uint8_t brightness;
  bool blinkColon;
  uint8_t bottomMode;
  uint8_t topFontStyle;
  uint8_t bottomFontStyle;
  uint16_t scrollSpeedMs;
  char scrollText[MAX_SCROLL_TEXT + 1];
  bool buzzerEnabled; // Sound the GPIO11 buzzer when a countdown reaches zero.
  uint16_t daysLeft;    // Manual DAYS LEFT value shown by the dedicated bottom-row mode.
  char adminPin[MAX_ADMIN_PIN + 1]; // Empty = no auth required (backward compatible default).
};

struct TimerState {
  bool running;
  bool countdown;
  uint32_t baseSeconds;
  uint32_t elapsedBeforeStartMs;
  uint32_t startedAtMs;
};

DMD *dmd = nullptr;
hw_timer_t *dmdTimer = nullptr;
volatile uint8_t displayBrightnessPercent = 60;
TaskHandle_t dmdScanTaskHandle = nullptr; // Task that actually drives the panel; see triggerScan() below.

RTC_DS1307 rtc;
bool rtcAvailable = false;
TinyGPSPlus gps;
// NMEA RMC term 2 is the navigation status: A = valid/active fix,
// V = void/invalid. Support GPS-only and common multi-GNSS talkers.
TinyGPSCustom gpsRmcStatusGP(gps, "GPRMC", 2);
TinyGPSCustom gpsRmcStatusGN(gps, "GNRMC", 2);
TinyGPSCustom gpsRmcStatusGL(gps, "GLRMC", 2);
HardwareSerial GPSSerial(2);

Preferences prefs;
AsyncWebServer server(80);
AsyncWebSocket ws("/ws");
DNSServer dnsServer;
SemaphoreHandle_t stateMutex = nullptr;
SemaphoreHandle_t prefsMutex = nullptr;

uint32_t lastApHealthCheckMs = 0;
uint32_t lastHeapLogMs = 0;
uint32_t lastWsCleanupMs = 0;

// Keep station reconnection and diagnostic logging infrequent so periodic
// background work cannot cause a visible disturbance in the P10 refresh.
static constexpr uint32_t WIFI_RETRY_INTERVAL_MS = 300000UL;  // 5 minutes
static constexpr uint32_t HEALTH_LOG_INTERVAL_MS = 600000UL;  // 10 minutes

Config cfg{};
TimerState timerState{};

// Local calendar-day index used to automatically reduce DAYS LEFT once per day.
// Stored in NVS so rebooting does not reset or double-count the daily rollover.
uint32_t daysLeftLastLocalDay = 0;

uint32_t identifyUntilMs = 0; // Non-zero while the "panel identify" test pattern is showing.
uint32_t rebootAtMs = 0;      // Non-zero once /api/reboot has scheduled a restart.

// Non-blocking countdown/DAYS LEFT buzzer patterns (GPIO 11).
bool buzzerActive = false;
uint8_t buzzerBeepsDone = 0;
uint8_t buzzerBeepsTarget = 3;
uint16_t buzzerOnDurationMs = 250;
uint16_t buzzerGapDurationMs = 150;
uint32_t buzzerNextToggleMs = 0;

bool apActive = false;
bool staConnected = false;
bool wifiConnecting = false;
volatile bool wifiReconnectRequested = false;
bool mdnsStarted = false;
uint32_t wifiConnectStartedMs = 0;
uint32_t wifiAttemptCount = 0;
wl_status_t lastWifiStatus = WL_IDLE_STATUS;
char wifiLastMessage[96] = "Station Wi-Fi not configured";
char wifiStateCode[24] = "not_configured";
volatile bool statusPushRequested = true;
volatile bool configSaveRequested = false;
uint32_t configSaveRequestedAtMs = 0;
uint32_t stateRevision = 1;
bool ntpConfigured = false;
bool gpsTimeValid = false;
bool gpsRmcFixActive = false;
uint32_t gpsRmcStatusAtMs = 0;
char gpsRmcStatus = 'V';
bool gpsTimeEverValid = false;
bool ntpTimeValid = false;
int32_t ntpGpsDeltaSeconds = 0;

uint32_t gpsUtcEpoch = 0;
uint32_t gpsEpochCapturedAtMs = 0;
uint32_t lastRtcDisciplineMs = 0;
uint32_t lastNtpSeenMs = 0;
uint32_t lastWifiAttemptMs = 0;
uint32_t lastWsPushMs = 0;
uint32_t lastRenderMs = 0;
volatile uint32_t loopHeartbeatMs = 0;
TaskHandle_t freezeGuardTaskHandle = nullptr;
uint32_t lastTimeResolveMs = 0;
uint32_t compileFallbackEpoch = 0;
uint32_t compileFallbackCapturedAtMs = 0;

DateTime currentLocalTime(2024, 1, 1, 0, 0, 0);
uint32_t currentUtcEpoch = 0;
ActiveTimeSource activeTimeSource = SOURCE_INTERNAL;
bool colonVisible = true;

int scrollX = CANVAS_WIDTH;
uint32_t lastScrollStepMs = 0;
volatile bool scrollResetRequested = true;
uint8_t lastRenderedBottomMode = 255;
char lastRenderedScrollText[MAX_SCROLL_TEXT + 1] = "";

// -----------------------------------------------------------------------------
// Safe state helpers
// -----------------------------------------------------------------------------
bool lockState(TickType_t timeout = pdMS_TO_TICKS(250)) {
  return stateMutex && xSemaphoreTake(stateMutex, timeout) == pdTRUE;
}

void unlockState() {
  if (stateMutex) xSemaphoreGive(stateMutex);
}

bool lockPrefs(TickType_t timeout = pdMS_TO_TICKS(1000)) {
  return prefsMutex && xSemaphoreTake(prefsMutex, timeout) == pdTRUE;
}

void unlockPrefs() {
  if (prefsMutex) xSemaphoreGive(prefsMutex);
}

Config getConfigSnapshot() {
  Config out{};
  if (lockState()) {
    out = cfg;
    unlockState();
  }
  return out;
}

TimerState getTimerSnapshot() {
  TimerState out{};
  if (lockState()) {
    out = timerState;
    unlockState();
  }
  return out;
}

uint8_t clampU8(int value, int minimum, int maximum) {
  if (value < minimum) return static_cast<uint8_t>(minimum);
  if (value > maximum) return static_cast<uint8_t>(maximum);
  return static_cast<uint8_t>(value);
}

uint16_t clampU16(int value, int minimum, int maximum) {
  if (value < minimum) return static_cast<uint16_t>(minimum);
  if (value > maximum) return static_cast<uint16_t>(maximum);
  return static_cast<uint16_t>(value);
}

void copyString(char *destination, size_t destinationSize, const char *source) {
  if (!destination || destinationSize == 0) return;
  strlcpy(destination, source ? source : "", destinationSize);
}

void sanitizeConfig(Config &value) {
  value.utcOffsetMinutes = static_cast<int16_t>(max(-720, min(840, static_cast<int>(value.utcOffsetMinutes))));
  value.brightness = clampU8(value.brightness, 5, 100);
  value.bottomMode = clampU8(value.bottomMode, BOTTOM_OFF, BOTTOM_DAYS_LEFT);
  value.daysLeft = clampU16(value.daysLeft, 0, 9999);
  value.topFontStyle = clampU8(value.topFontStyle, FONT_CLASSIC, FONT_ELEGANT);
  value.bottomFontStyle = clampU8(value.bottomFontStyle, FONT_CLASSIC, FONT_ELEGANT);
  value.scrollSpeedMs = clampU16(value.scrollSpeedMs, 20, 250);
  value.wifiSsid[sizeof(value.wifiSsid) - 1] = '\0';
  value.wifiPass[sizeof(value.wifiPass) - 1] = '\0';
  value.timezoneId[sizeof(value.timezoneId) - 1] = '\0';
  value.scrollText[sizeof(value.scrollText) - 1] = '\0';
  value.adminPin[sizeof(value.adminPin) - 1] = '\0';
}

// -----------------------------------------------------------------------------
// Preferences persistence with migration from the earlier sketch
// -----------------------------------------------------------------------------
void loadConfig() {
  memset(&cfg, 0, sizeof(cfg));
  copyString(cfg.timezoneId, sizeof(cfg.timezoneId), "INDIA");
  cfg.utcOffsetMinutes = 330;
  cfg.use24h = true;
  cfg.brightness = 60;
  cfg.blinkColon = true;
  cfg.bottomMode = BOTTOM_COUNTDOWN;
  cfg.topFontStyle = FONT_CLASSIC;
  cfg.bottomFontStyle = FONT_CLASSIC;
  cfg.scrollSpeedMs = 80;
  copyString(cfg.scrollText, sizeof(cfg.scrollText), "WELCOME");
  cfg.buzzerEnabled = true;
  cfg.daysLeft = 0;
  cfg.adminPin[0] = '\0';

  if (!lockPrefs()) {
    Serial.println("ERROR: preferences lock unavailable; using defaults");
    sanitizeConfig(cfg);
    return;
  }
  prefs.begin(SETTINGS_NS, true);
  String value = prefs.getString("ssid", "");
  value.toCharArray(cfg.wifiSsid, sizeof(cfg.wifiSsid));
  value = prefs.getString("pass", "");
  value.toCharArray(cfg.wifiPass, sizeof(cfg.wifiPass));
  value = prefs.getString("tzid", "INDIA");
  value.toCharArray(cfg.timezoneId, sizeof(cfg.timezoneId));

  if (prefs.isKey("tzmin")) {
    cfg.utcOffsetMinutes = prefs.getShort("tzmin", 330);
  } else {
    cfg.utcOffsetMinutes = static_cast<int16_t>(prefs.getChar("utcoff", 11)) * 30;
  }

  cfg.use24h = prefs.getBool("h24", true);
  cfg.brightness = prefs.getUChar("bright", 60);
  cfg.blinkColon = prefs.getBool("blink", true);
  cfg.bottomMode = prefs.getUChar("bmode", BOTTOM_COUNTDOWN);
  cfg.topFontStyle = prefs.getUChar("topfont", FONT_CLASSIC);
  cfg.bottomFontStyle = prefs.getUChar("botfont", FONT_CLASSIC);
  cfg.scrollSpeedMs = prefs.getUShort("scspeed", 80);
  value = prefs.getString("scrolltxt", "WELCOME");
  value.toCharArray(cfg.scrollText, sizeof(cfg.scrollText));
  cfg.buzzerEnabled = prefs.getBool("buzzeren", true);
  cfg.daysLeft = prefs.getUShort("daysleft", 0);
  // Ignore the old baseline unless it was explicitly created by the RTC-only
  // logic. Older builds based this value on the active NTP/GPS/RTC display
  // source, which could cause an accidental two-day reduction after a source
  // correction.
  daysLeftLastLocalDay = prefs.getBool("daysrtc", false)
                           ? prefs.getUInt("daysdate", 0)
                           : 0;
  value = prefs.getString("apin", "");
  value.toCharArray(cfg.adminPin, sizeof(cfg.adminPin));
  prefs.end();
  unlockPrefs();

  sanitizeConfig(cfg);
  if (cfg.bottomMode == BOTTOM_UNUSED_5) cfg.bottomMode = BOTTOM_OFF;
}

void saveConfig() {
  Config snapshot = getConfigSnapshot();
  sanitizeConfig(snapshot);
  if (!lockPrefs()) return;
  prefs.begin(SETTINGS_NS, false);
  prefs.putString("ssid", snapshot.wifiSsid);
  prefs.putString("pass", snapshot.wifiPass);
  prefs.putString("tzid", snapshot.timezoneId);
  prefs.putShort("tzmin", snapshot.utcOffsetMinutes);
  prefs.putBool("h24", snapshot.use24h);
  prefs.putUChar("bright", snapshot.brightness);
  prefs.putBool("blink", snapshot.blinkColon);
  prefs.putUChar("bmode", snapshot.bottomMode);
  prefs.putUChar("topfont", snapshot.topFontStyle);
  prefs.putUChar("botfont", snapshot.bottomFontStyle);
  prefs.putUShort("scspeed", snapshot.scrollSpeedMs);
  prefs.putString("scrolltxt", snapshot.scrollText);
  prefs.putBool("buzzeren", snapshot.buzzerEnabled);
  prefs.putUShort("daysleft", snapshot.daysLeft);
  prefs.putUInt("daysdate", daysLeftLastLocalDay);
  prefs.putBool("daysrtc", true);
  prefs.putString("apin", snapshot.adminPin);
  prefs.end();
  unlockPrefs();
}

// -----------------------------------------------------------------------------
// Display scan and brightness
// -----------------------------------------------------------------------------
void setDisplayBrightness(uint8_t percent) {
  // Stability-first brightness control. The previous implementation busy-waited
  // for as much as 620 us during every 800 us scan period, consuming most of
  // core 1 at low slider values. Keep only the requested percentage here; the
  // scan task applies lightweight temporal blanking without any busy-wait.
  // The HUB12 OE duty on this panel behaves opposite to the UI percentage.
  // Keep the saved/UI value intuitive: 5 = dim, 100 = bright, while the
  // scan task receives the inverted internal duty value.
  const uint8_t uiPercent = clampU8(percent, 5, 100);
  displayBrightnessPercent = 105 - uiPercent;
}

// -----------------------------------------------------------------------------
// BUGFIX (this pass): the previous version called dmd->scanDisplayBySPI() and
// FAST_DELAY_US() directly from this hardware-timer interrupt. scanDisplayBySPI()
// uses the Arduino SPIClass, which takes a FreeRTOS mutex on every transfer --
// and taking a mutex from ISR context is illegal on ESP32/S3 and panics almost
// immediately, which is exactly the "boot loop, comment out DMD and it boots"
// symptom this device was showing.
//
// The fix: the ISR does the absolute minimum -- it just wakes a dedicated task
// via a task notification (safe from ISR context, unlike a mutex). All the real
// work (the SPI scan itself, and the busy-wait that implements brightness
// dimming) now happens in dmdScanTask(), running in normal task context where
// taking the SPI mutex is legal. The hardware timer still fires at exactly
// DMD_SCAN_PERIOD_US, so refresh timing is just as precise as before.
// -----------------------------------------------------------------------------
void IRAM_ATTR triggerScan() {
  if (!dmdScanTaskHandle) return;
  BaseType_t higherPriorityTaskWoken = pdFALSE;
  vTaskNotifyGiveFromISR(dmdScanTaskHandle, &higherPriorityTaskWoken);
  if (higherPriorityTaskWoken) portYIELD_FROM_ISR();
}

void dmdScanTask(void *parameter) {
  for (;;) {
    // Block until the hardware timer requests the next display scan. pdTRUE
    // clears any accumulated notifications so the task cannot run repeatedly
    // trying to catch up after Wi-Fi or filesystem activity.
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

    if (dmd) {
      dmd->scanDisplayBySPI();

      // Lightweight brightness modulation: no delay/busy-wait. A phase
      // accumulator distributes enabled scans evenly and immediately blanks
      // skipped scans. This leaves CPU time for loop(), Wi-Fi and AsyncTCP.
      static uint16_t brightnessAccumulator = 0;
      brightnessAccumulator += displayBrightnessPercent;
      if (brightnessAccumulator >= 100) {
        brightnessAccumulator -= 100; // Keep this scan visible until next scan.
      } else {
        digitalWrite(PIN_DMD_nOE, HIGH); // Blank this scan.
      }
    }

    // BUGFIX (this pass): this used to end with vTaskDelay(1), i.e. an extra,
    // *unconditional* one-tick sleep after every single row scan. On top of
    // the DMD_SCAN_PERIOD_US(600us) hardware-timer cadence, that stacked an
    // extra ~1 FreeRTOS tick of stall onto every scan -- on boards where the
    // tick rate is 100 Hz that's a 10ms stall after an 800us scan, more than
    // 10x the intended period. Two visible symptoms followed directly from
    // this: (1) the refresh cadence became slow and uneven -- the "goes
    // blank and comes back" flicker -- and (2) since the deliberate ON-time
    // busy-wait above (which is what setDisplayBrightness() actually
    // controls) was only ever a small fraction of that real, stretched-out
    // period, changing brightness barely changed the panel's actual duty
    // cycle, which is why the brightness slider appeared to do very little.
    //
    // No extra delay is needed here: ulTaskNotifyTake(..., portMAX_DELAY)
    // above already blocks (i.e. yields the CPU) for the remainder of every
    // period until the next timer notification arrives, which is exactly
    // when loopTask, Wi-Fi and AsyncTCP get to run. configureWatchdog() does
    // not register this task or loopTask with the task watchdog, so there is
    // no starvation risk from removing it.
  }
}

// -----------------------------------------------------------------------------
// Wi-Fi: permanent AP plus optional station connection
// -----------------------------------------------------------------------------
void setWifiMessage(const char *message) {
  copyString(wifiLastMessage, sizeof(wifiLastMessage), message);
}

void setWifiState(const char *state) {
  copyString(wifiStateCode, sizeof(wifiStateCode), state);
}

const char *wifiStatusName(wl_status_t status) {
  switch (status) {
    case WL_CONNECTED: return "Connected";
    case WL_NO_SSID_AVAIL: return "Network not found";
    case WL_CONNECT_FAILED: return "Connection rejected";
    case WL_CONNECTION_LOST: return "Connection lost";
    case WL_DISCONNECTED: return "Disconnected";
    case WL_IDLE_STATUS: return "Idle";
    default: return "Unavailable";
  }
}

const char *wifiStateName(const Config &snapshot) {
  (void)snapshot;
  return wifiStateCode;
}

void beginStationConnection(const Config &snapshot) {
  lastWifiAttemptMs = millis();
  wifiConnectStartedMs = lastWifiAttemptMs;
  ++wifiAttemptCount;
  staConnected = false;
  ntpConfigured = false;
  WiFi.disconnect(false, false);

  if (strlen(snapshot.wifiSsid) == 0) {
    wifiConnecting = false;
    setWifiState("not_configured");
    setWifiMessage("No station network is configured; use the setup hotspot");
    statusPushRequested = true;
    return;
  }

  wifiConnecting = true;
  setWifiState("connecting");
  char message[96];
  snprintf(message, sizeof(message), "Connecting to %s", snapshot.wifiSsid);
  setWifiMessage(message);
  WiFi.begin(snapshot.wifiSsid, snapshot.wifiPass);
  statusPushRequested = true;
}

void setupWifi() {
  WiFi.persistent(false);
  WiFi.setAutoReconnect(true);
  WiFi.mode(WIFI_AP_STA);
  WiFi.setSleep(false); // Improves AP/control-page responsiveness during station reconnects.
  apActive = WiFi.softAP(AP_SSID, AP_PASSWORD);
  if (apActive) dnsServer.start(53, "*", WiFi.softAPIP());

  Config snapshot = getConfigSnapshot();
  beginStationConnection(snapshot);

  if (MDNS.begin(HOSTNAME)) {
    mdnsStarted = true;
    MDNS.addService("http", "tcp", 80);
  }
}

void serviceApHealth() {
  if (millis() - lastApHealthCheckMs < 10000UL) return;
  lastApHealthCheckMs = millis();

  const wifi_mode_t mode = WiFi.getMode();
  const bool apModeEnabled = (mode == WIFI_AP || mode == WIFI_AP_STA);
  const IPAddress apIp = WiFi.softAPIP();
  const bool apHasAddress = apIp != IPAddress(0, 0, 0, 0);

  if (!apModeEnabled || !apActive || !apHasAddress) {
    Serial.println("WARN: setup AP was not healthy; restarting AP mode");
    WiFi.mode(WIFI_AP_STA);
    WiFi.setSleep(false);
    apActive = WiFi.softAP(AP_SSID, AP_PASSWORD);
    if (apActive) {
      dnsServer.stop();
      dnsServer.start(53, "*", WiFi.softAPIP());
      Serial.print("AP recovered at ");
      Serial.println(WiFi.softAPIP());
    } else {
      Serial.println("ERROR: AP recovery failed");
    }
    statusPushRequested = true;
  }
}

void configureNtpIfNeeded() {
  if (!staConnected || ntpConfigured) return;
  configTime(0, 0, "pool.ntp.org", "time.google.com", "time.cloudflare.com");
  ntpConfigured = true;
}

void serviceWifi() {
  if (wifiReconnectRequested) {
    wifiReconnectRequested = false;
    Config snapshot = getConfigSnapshot();
    beginStationConnection(snapshot);
    return;
  }

  const wl_status_t status = WiFi.status();
  const bool connectedNow = status == WL_CONNECTED;

  if (status != lastWifiStatus) {
    lastWifiStatus = status;
    statusPushRequested = true;
  }

  if (connectedNow) {
    if (!staConnected || wifiConnecting) {
      staConnected = true;
      wifiConnecting = false;
      setWifiState("connected");
      char message[96];
      snprintf(message, sizeof(message), "Connected to %s", WiFi.SSID().c_str());
      setWifiMessage(message);
      configureNtpIfNeeded();
      statusPushRequested = true;
    }
  } else if (staConnected) {
    staConnected = false;
    wifiConnecting = false;
    ntpConfigured = false;
    setWifiState("connection_lost");
    setWifiMessage("Station connection lost; automatic retry is scheduled");
    statusPushRequested = true;
  }

  if (wifiConnecting) {
    if (millis() - wifiConnectStartedMs < 18000UL) return;

    wifiConnecting = false;
    if (status == WL_NO_SSID_AVAIL) {
      setWifiState("not_found");
      setWifiMessage("Network not found. Check the SSID or move the clock closer");
    } else if (status == WL_CONNECT_FAILED) {
      setWifiState("connection_failed");
      setWifiMessage("Connection rejected. Check the Wi-Fi password");
    } else {
      setWifiState("disconnected");
      setWifiMessage("Connection timed out. The clock will retry automatically");
    }
    WiFi.disconnect(false, false);
    statusPushRequested = true;
  }

  Config snapshot = getConfigSnapshot();
  if (!staConnected && !wifiConnecting && strlen(snapshot.wifiSsid) > 0 &&
      millis() - lastWifiAttemptMs >= WIFI_RETRY_INTERVAL_MS) {
    beginStationConnection(snapshot);
  }
}

// -----------------------------------------------------------------------------
// Time sources and cross-checking
// -----------------------------------------------------------------------------
uint32_t dateTimeToUtcEpoch(TinyGPSDate &date, TinyGPSTime &gpsTime) {
  DateTime utc(date.year(), date.month(), date.day(), gpsTime.hour(), gpsTime.minute(), gpsTime.second());
  return utc.unixtime();
}

void applyRmcStatusUpdate(TinyGPSCustom &field) {
  if (!field.isUpdated()) return;
  const char *value = field.value();
  gpsRmcStatus = (value && value[0]) ? value[0] : 'V';
  gpsRmcFixActive = gpsRmcStatus == 'A';
  gpsRmcStatusAtMs = millis();
}

void feedGps() {
  while (GPSSerial.available() > 0) gps.encode(GPSSerial.read());

  // TinyGPS++ may retain syntactically valid date/time fields even when RMC
  // reports V. GPS can therefore become the time source only while a fresh
  // RMC sentence explicitly reports A (active navigation fix).
  applyRmcStatusUpdate(gpsRmcStatusGP);
  applyRmcStatusUpdate(gpsRmcStatusGN);
  applyRmcStatusUpdate(gpsRmcStatusGL);

  const bool rmcStatusFresh = gpsRmcStatusAtMs != 0 &&
                              millis() - gpsRmcStatusAtMs < 3500UL;
  if (!rmcStatusFresh) gpsRmcFixActive = false;
  const bool freshActiveRmc = rmcStatusFresh && gpsRmcFixActive;
  gpsTimeValid = freshActiveRmc && gps.date.isValid() && gps.time.isValid() &&
                 gps.date.age() < 3500UL && gps.time.age() < 3500UL;

  if (gpsTimeValid && (gps.time.isUpdated() || gps.date.isUpdated())) {
    gpsUtcEpoch = dateTimeToUtcEpoch(gps.date, gps.time);
    gpsEpochCapturedAtMs = millis();
    gpsTimeEverValid = true;
  }
}

uint32_t currentGpsEpoch() {
  if (!gpsTimeValid || gpsUtcEpoch == 0) return 0;
  return gpsUtcEpoch + ((millis() - gpsEpochCapturedAtMs) / 1000UL);
}

uint32_t currentNtpEpoch() {
  // NTP is considered an active source only while station Wi-Fi is actually
  // connected. A previously synchronized ESP32 system clock must not continue
  // to outrank GPS or RTC after the network has disconnected.
  if (!staConnected) return 0;

  time_t now = time(nullptr);
  if (now < 1700000000) return 0;
  lastNtpSeenMs = millis();
  return static_cast<uint32_t>(now);
}

void disciplineRtc(uint32_t referenceUtcEpoch) {
  if (!rtcAvailable || referenceUtcEpoch < 1700000000UL) return;
  // The first valid NTP/GPS result updates the RTC immediately after boot.
  // Later corrections are limited to once per minute.
  if (lastRtcDisciplineMs != 0 && millis() - lastRtcDisciplineMs < 60000UL) return;
  lastRtcDisciplineMs = millis();
  const uint32_t rtcEpoch = rtc.now().unixtime();
  const int32_t difference = static_cast<int32_t>(referenceUtcEpoch - rtcEpoch);
  if (abs(difference) > 1) rtc.adjust(DateTime(referenceUtcEpoch));
}

const char *timeSourceName(ActiveTimeSource source) {
  switch (source) {
    case SOURCE_GPS: return "GPS";
    case SOURCE_NTP: return "NTP";
    case SOURCE_RTC: return "RTC";
    default: return "Internal";
  }
}

void resolveTime() {
  if (millis() - lastTimeResolveMs < 200UL) return;
  lastTimeResolveMs = millis();

  const uint32_t gpsEpoch = currentGpsEpoch();
  const uint32_t ntpEpoch = currentNtpEpoch();
  ntpTimeValid = ntpEpoch != 0;

  if (gpsEpoch != 0 && ntpEpoch != 0) {
    ntpGpsDeltaSeconds = static_cast<int32_t>(ntpEpoch - gpsEpoch);
  } else {
    ntpGpsDeltaSeconds = 0;
  }

  // Required priority for valid/connected sources:
  // NTP connected > GPS satellite fix > RTC fallback.
  // A disconnected NTP service or GPS without a valid satellite date/time fix
  // is treated as unavailable and can never override the RTC.
  if (ntpEpoch != 0) {
    currentUtcEpoch = ntpEpoch;
    activeTimeSource = SOURCE_NTP;
    disciplineRtc(ntpEpoch);
  } else if (gpsEpoch != 0) {
    currentUtcEpoch = gpsEpoch;
    activeTimeSource = SOURCE_GPS;
    disciplineRtc(gpsEpoch);
  } else if (rtcAvailable) {
    currentUtcEpoch = rtc.now().unixtime();
    activeTimeSource = SOURCE_RTC;
  } else {
    currentUtcEpoch = compileFallbackEpoch + ((millis() - compileFallbackCapturedAtMs) / 1000UL);
    activeTimeSource = SOURCE_INTERNAL;
  }

  Config snapshot = getConfigSnapshot();
  currentLocalTime = DateTime(currentUtcEpoch + static_cast<int32_t>(snapshot.utcOffsetMinutes) * 60L);
}

void startDaysLeftAlarm();

// Return the RTC-backed local calendar-day index used only by DAYS LEFT.
// This deliberately does not use currentLocalTime or activeTimeSource, so an
// NTP/GPS/RTC source switch cannot add or remove days from the countdown. The
// DS1307 continues running from its backup cell while the ESP32 is powered off.
uint32_t rtcLocalDayIndex() {
  if (!rtcAvailable || !rtc.isrunning()) return 0;
  Config snapshot = getConfigSnapshot();
  const int64_t localEpoch = static_cast<int64_t>(rtc.now().unixtime()) +
                             static_cast<int64_t>(snapshot.utcOffsetMinutes) * 60LL;
  if (localEpoch <= 0) return 0;
  return static_cast<uint32_t>(localEpoch / 86400LL);
}

// Every RTC local-date transition reduces DAYS LEFT exactly once. Because the
// baseline is stored in NVS, rebooting does not reset it, and a multi-day power
// loss is caught up from the still-running RTC when power returns.
uint32_t completedDaysLeftRolloverDay() {
  return rtcLocalDayIndex();
}

// Commit only the countdown fields immediately. This is intentionally separate
// from the delayed full-settings save so a power failure immediately after
// midnight cannot restore yesterday's DAYS LEFT value.
void saveDaysLeftStateImmediately() {
  Config snapshot = getConfigSnapshot();
  if (!lockPrefs()) return;
  prefs.begin(SETTINGS_NS, false);
  prefs.putUShort("daysleft", snapshot.daysLeft);
  prefs.putUInt("daysdate", daysLeftLastLocalDay);
  prefs.putBool("daysrtc", true);
  prefs.end();
  unlockPrefs();
}

void serviceDaysLeftRollover() {
  const uint32_t completedDay = completedDaysLeftRolloverDay();
  if (completedDay == 0) return;

  // Establish today as the baseline without subtracting immediately when no
  // saved baseline exists.
  if (daysLeftLastLocalDay == 0) {
    daysLeftLastLocalDay = completedDay;
    saveDaysLeftStateImmediately();
    return;
  }

  // An authoritative time correction may move the date backwards. Reset the
  // baseline without increasing the number or counting a date twice.
  if (completedDay < daysLeftLastLocalDay) {
    daysLeftLastLocalDay = completedDay;
    saveDaysLeftStateImmediately();
    return;
  }

  if (completedDay == daysLeftLastLocalDay) return;

  const uint32_t elapsedRollovers = completedDay - daysLeftLastLocalDay;
  bool changed = false;
  bool reachedZero = false;
  if (lockState()) {
    const uint16_t previousDays = cfg.daysLeft;
    const uint16_t reduction = static_cast<uint16_t>(elapsedRollovers < cfg.daysLeft ? elapsedRollovers : cfg.daysLeft);
    if (reduction > 0) {
      cfg.daysLeft -= reduction;
      reachedZero = previousDays > 0 && cfg.daysLeft == 0;
      ++stateRevision;
      changed = true;
    }
    unlockState();
  }

  daysLeftLastLocalDay = completedDay;
  saveDaysLeftStateImmediately();
  if (changed) {
    statusPushRequested = true;
    Config snapshot = getConfigSnapshot();
    if (reachedZero && snapshot.buzzerEnabled) startDaysLeftAlarm();
  }
}

// -----------------------------------------------------------------------------
// Timer state
// -----------------------------------------------------------------------------
uint32_t timerElapsedMs(const TimerState &state) {
  uint32_t elapsed = state.elapsedBeforeStartMs;
  if (state.running) elapsed += millis() - state.startedAtMs;
  return elapsed;
}

uint32_t timerElapsedSeconds(const TimerState &state) {
  return timerElapsedMs(state) / 1000UL;
}

void stopTimerAtCurrentElapsed() {
  if (!lockState()) return;
  if (timerState.running) {
    timerState.elapsedBeforeStartMs += millis() - timerState.startedAtMs;
    timerState.running = false;
  }
  unlockState();
}

// -----------------------------------------------------------------------------
// Buzzer (GPIO 11): non-blocking patterns for countdown completion and the
// DAYS LEFT transition to zero. It never delays display or web processing.
// -----------------------------------------------------------------------------
void startBuzzerPattern(uint8_t beepCount, uint16_t onMs, uint16_t gapMs) {
  buzzerActive = true;
  buzzerBeepsDone = 0;
  buzzerBeepsTarget = beepCount == 0 ? 1 : beepCount;
  buzzerOnDurationMs = onMs < 50 ? 50 : onMs;
  buzzerGapDurationMs = gapMs;
  buzzerNextToggleMs = millis();
  digitalWrite(PIN_BUZZER, LOW);
}

void startCountdownAlarm() {
  startBuzzerPattern(3, 250, 150);
}

void startDaysLeftAlarm() {
  startBuzzerPattern(1, 700, 0);
}

void silenceBuzzer() {
  buzzerActive = false;
  digitalWrite(PIN_BUZZER, LOW);
}

void serviceBuzzer() {
  if (!buzzerActive) return;
  if (static_cast<int32_t>(millis() - buzzerNextToggleMs) < 0) return;

  const bool currentlyOn = digitalRead(PIN_BUZZER) == HIGH;
  if (currentlyOn) {
    digitalWrite(PIN_BUZZER, LOW);
    ++buzzerBeepsDone;
    if (buzzerBeepsDone >= buzzerBeepsTarget) {
      buzzerActive = false;
      return;
    }
    buzzerNextToggleMs = millis() + buzzerGapDurationMs;
  } else {
    digitalWrite(PIN_BUZZER, HIGH);
    buzzerNextToggleMs = millis() + buzzerOnDurationMs;
  }
}

void serviceTimerCompletion() {
  TimerState snapshot = getTimerSnapshot();
  if (snapshot.running && snapshot.countdown && timerElapsedSeconds(snapshot) >= snapshot.baseSeconds) {
    if (lockState()) {
      timerState.elapsedBeforeStartMs = timerState.baseSeconds * 1000UL;
      timerState.running = false;
      unlockState();
      Config snapshotCfg = getConfigSnapshot();
      if (snapshotCfg.buzzerEnabled) startCountdownAlarm();
    }
  }
}

// -----------------------------------------------------------------------------
// Text and seven-segment rendering
// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
// "Big" style: keeps the 2x horizontal presence of SystemFont5x7, while its
// seven source rows are proportionally mapped into exactly 13 output rows.
// This preserves a large readable style without allowing any glyph to exceed
// the requested 13-pixel character-height limit.
// -----------------------------------------------------------------------------
#define BIG_SCALE_X 2
#define BIG_TARGET_HEIGHT 13

int bigCharWidth(unsigned char letter) {
  return dmd->charWidth(letter) * BIG_SCALE_X;
}

int drawBigChar(int x, int y, unsigned char letter) {
  if (letter == ' ') return bigCharWidth(letter);

  const uint8_t *font = SystemFont5x7;
  const uint8_t height = pgm_read_byte(font + FONT_HEIGHT);
  const uint8_t bytes = (height + 7) / 8;
  const uint8_t firstChar = pgm_read_byte(font + FONT_FIRST_CHAR);
  const uint8_t charCount = pgm_read_byte(font + FONT_CHAR_COUNT);
  if (letter < firstChar || letter >= (firstChar + charCount)) return 0;
  const uint8_t c = letter - firstChar;

  uint16_t index = 0;
  uint8_t width = 0;
  const bool fixedWidth = (pgm_read_byte(font + FONT_LENGTH) == 0 && pgm_read_byte(font + FONT_LENGTH + 1) == 0);
  if (fixedWidth) {
    width = pgm_read_byte(font + FONT_FIXED_WIDTH);
    index = c * bytes * width + FONT_WIDTH_TABLE;
  } else {
    for (uint8_t i = 0; i < c; ++i) index += pgm_read_byte(font + FONT_WIDTH_TABLE + i);
    index = index * bytes + charCount + FONT_WIDTH_TABLE;
    width = pgm_read_byte(font + FONT_WIDTH_TABLE + c);
  }

  for (uint8_t j = 0; j < width; ++j) {
    for (uint8_t i = bytes - 1; i < 254; --i) {
      const uint8_t data = pgm_read_byte(font + index + j + (i * width));
      int offset = i * 8;
      if (i == bytes - 1 && bytes > 1) offset = height - 8;
      for (uint8_t k = 0; k < 8; ++k) {
        const int sourceY = offset + k;
        if (sourceY >= i * 8 && sourceY < height && (data & (1 << k))) {
          const int outputY0 = y + (sourceY * BIG_TARGET_HEIGHT) / height;
          const int outputY1 = y + (((sourceY + 1) * BIG_TARGET_HEIGHT) / height) - 1;
          dmd->drawFilledBox(x + j * BIG_SCALE_X, outputY0,
                              x + j * BIG_SCALE_X + (BIG_SCALE_X - 1), outputY1,
                              GRAPHICS_NORMAL);
        }
      }
    }
  }
  return width * BIG_SCALE_X;
}

int bigTextWidth(const char *text) {
  if (!text) return 0;
  int width = 0;
  for (size_t i = 0; text[i] != '\0'; ++i) {
    width += bigCharWidth(static_cast<unsigned char>(text[i]));
    if (text[i + 1] != '\0') width += BIG_SCALE_X;
  }
  return width;
}

void drawBigText(int x, int y, const char *text) {
  if (!text) return;
  int cursor = x;
  for (size_t i = 0; text[i] != '\0'; ++i) {
    cursor += drawBigChar(cursor, y, static_cast<unsigned char>(text[i])) + BIG_SCALE_X;
    if (cursor >= CANVAS_WIDTH) break;
  }
}

// Elegant condensed font: proportional SystemFont5x7 glyphs are optically
// remapped into a centered 12-pixel height. It remains narrow enough for long
// top- or bottom-row content while looking much taller and cleaner than 5x7.
#define ELEGANT_TARGET_HEIGHT 12
#define ELEGANT_SPACING 1

int elegantCharWidth(unsigned char letter) {
  dmd->selectFont(SystemFont5x7);
  return dmd->charWidth(letter);
}

int drawElegantChar(int x, int y, unsigned char letter) {
  if (letter == ' ') return elegantCharWidth(letter);

  const uint8_t *font = SystemFont5x7;
  const uint8_t height = pgm_read_byte(font + FONT_HEIGHT);
  const uint8_t bytes = (height + 7) / 8;
  const uint8_t firstChar = pgm_read_byte(font + FONT_FIRST_CHAR);
  const uint8_t charCount = pgm_read_byte(font + FONT_CHAR_COUNT);
  if (letter < firstChar || letter >= firstChar + charCount) return 0;
  const uint8_t c = letter - firstChar;

  uint16_t index = 0;
  uint8_t width = 0;
  const bool fixedWidth = pgm_read_byte(font + FONT_LENGTH) == 0 &&
                          pgm_read_byte(font + FONT_LENGTH + 1) == 0;
  if (fixedWidth) {
    width = pgm_read_byte(font + FONT_FIXED_WIDTH);
    index = c * bytes * width + FONT_WIDTH_TABLE;
  } else {
    for (uint8_t i = 0; i < c; ++i) index += pgm_read_byte(font + FONT_WIDTH_TABLE + i);
    index = index * bytes + charCount + FONT_WIDTH_TABLE;
    width = pgm_read_byte(font + FONT_WIDTH_TABLE + c);
  }

  for (uint8_t column = 0; column < width; ++column) {
    for (uint8_t byteIndex = 0; byteIndex < bytes; ++byteIndex) {
      const uint8_t data = pgm_read_byte(font + index + column + byteIndex * width);
      for (uint8_t bit = 0; bit < 8; ++bit) {
        const int sourceY = byteIndex * 8 + bit;
        if (sourceY >= height || !(data & (1 << bit))) continue;
        const int y0 = y + (sourceY * ELEGANT_TARGET_HEIGHT) / height;
        const int y1 = y + ((sourceY + 1) * ELEGANT_TARGET_HEIGHT) / height - 1;
        dmd->drawLine(x + column, y0, x + column, max(y0, y1), GRAPHICS_NORMAL);
      }
    }
  }
  return width;
}

int elegantTextWidth(const char *text) {
  if (!text) return 0;
  int width = 0;
  for (size_t i = 0; text[i] != '\0'; ++i) {
    width += elegantCharWidth(static_cast<unsigned char>(text[i]));
    if (text[i + 1] != '\0') width += ELEGANT_SPACING;
  }
  return width;
}

void drawElegantText(int x, int y, const char *text) {
  if (!text) return;
  int cursor = x;
  for (size_t i = 0; text[i] != '\0'; ++i) {
    cursor += drawElegantChar(cursor, y, static_cast<unsigned char>(text[i]));
    if (text[i + 1] != '\0') cursor += ELEGANT_SPACING;
    if (cursor >= CANVAS_WIDTH) break;
  }
}

// A row is 16px tall. The tallest style is 13px and is centered with a
// one-pixel top margin; all other matrix styles remain comfortably smaller.
int textBaselineY(int rowY, uint8_t style) {
  if (style == FONT_BIG) return rowY + 1;
  if (style == FONT_ELEGANT) return rowY + 2;
  return rowY + 4;
}

uint8_t effectiveTextStyle(uint8_t style) {
  return style == FONT_DIGITAL ? FONT_BOLD : style;
}

int textWidth(const char *text, uint8_t style) {
  if (!text) return 0;
  if (style == FONT_BIG) return bigTextWidth(text);
  if (style == FONT_ELEGANT) return elegantTextWidth(text);
  dmd->selectFont(SystemFont5x7);
  const int spacing = style == FONT_DIGITAL ? 0 : 1;
  int width = 0;
  for (size_t i = 0; text[i] != '\0'; ++i) {
    width += dmd->charWidth(static_cast<unsigned char>(text[i]));
    if (text[i + 1] != '\0') width += spacing;
  }
  if ((style == FONT_BOLD || style == FONT_SHADOW) && width > 0) width += 1;
  return width;
}

void drawTextRaw(int x, int y, const char *text, byte graphicsMode, int spacing) {
  if (!text) return;
  int cursor = x;
  for (size_t i = 0; text[i] != '\0'; ++i) {
    const unsigned char character = static_cast<unsigned char>(text[i]);
    const int width = dmd->drawChar(cursor, y, character, graphicsMode);
    cursor += max(0, width) + spacing;
    if (cursor >= CANVAS_WIDTH) break;
  }
}

void drawStyledText(int x, int y, const char *text, uint8_t style) {
  if (style == FONT_BIG) {
    drawBigText(x, y, text);
    return;
  }
  if (style == FONT_ELEGANT) {
    drawElegantText(x, y, text);
    return;
  }
  dmd->selectFont(SystemFont5x7);
  const int spacing = style == FONT_DIGITAL ? 0 : 1;
  // Shadow: a soft duplicate offset down-and-right, drawn first so the crisp
  // primary glyph (drawn next, at the true position) sits cleanly on top.
  if (style == FONT_SHADOW) drawTextRaw(x + 1, y + 1, text, GRAPHICS_OR, spacing);
  drawTextRaw(x, y, text, GRAPHICS_NORMAL, spacing);
  if (style == FONT_BOLD) drawTextRaw(x + 1, y, text, GRAPHICS_OR, spacing);
}

void drawCenteredText(int rowY, const char *text, uint8_t style) {
  const int width = textWidth(text, style);
  drawStyledText(max(0, (CANVAS_WIDTH - width) / 2), textBaselineY(rowY, style), text, style);
}

const uint8_t DIGIT_SEGMENTS[10] = {
  0b1111110, // 0: a b c d e f
  0b0110000, // 1
  0b1101101, // 2
  0b1111001, // 3
  0b0110011, // 4
  0b1011011, // 5
  0b1011111, // 6
  0b1110000, // 7
  0b1111111, // 8
  0b1111011  // 9
};

void drawSegmentLine(int x1, int y1, int x2, int y2, int thickness) {
  for (int offset = 0; offset < thickness; ++offset) {
    if (y1 == y2) dmd->drawLine(x1, y1 + offset, x2, y2 + offset, GRAPHICS_NORMAL);
    else dmd->drawLine(x1 + offset, y1, x2 + offset, y2, GRAPHICS_NORMAL);
  }
}

// Seven-segment digit geometry. Every lit pixel remains inside a 13-pixel
// vertical envelope (y through y+12), including the 2-pixel strokes.
#define DIGIT_W        9
#define DIGIT_H        13
#define DIGIT_ADVANCE  10
#define COLON_W        2
#define COLON_ADVANCE  4

void drawSevenSegmentDigit(int x, int y, int digit) {
  if (digit < 0 || digit > 9) return;
  const uint8_t segments = DIGIT_SEGMENTS[digit];
  const int t = 2;
  if (segments & 0b1000000) drawSegmentLine(x + 2, y,      x + 6, y,      t); // top: rows 0-1
  if (segments & 0b0100000) drawSegmentLine(x + 7, y + 2,  x + 7, y + 5,  t); // upper-right
  if (segments & 0b0010000) drawSegmentLine(x + 7, y + 8,  x + 7, y + 10, t); // lower-right
  if (segments & 0b0001000) drawSegmentLine(x + 2, y + 11, x + 6, y + 11, t); // bottom: rows 11-12
  if (segments & 0b0000100) drawSegmentLine(x,     y + 8,  x,     y + 10, t); // lower-left
  if (segments & 0b0000010) drawSegmentLine(x,     y + 2,  x,     y + 5,  t); // upper-left
  if (segments & 0b0000001) drawSegmentLine(x + 2, y + 6,  x + 6, y + 6,  t); // middle: rows 6-7
}

void drawDigitalColon(int x, int y, bool visible) {
  if (!visible) return;
  dmd->drawFilledBox(x, y + 3, x + 1, y + 4, GRAPHICS_NORMAL);
  dmd->drawFilledBox(x, y + 8, x + 1, y + 9, GRAPHICS_NORMAL);
}

void drawDigitalHms(int rowY, uint32_t totalSeconds, bool blinkingColon, const char *meridiem = nullptr) {
  const uint32_t hours = (totalSeconds / 3600UL) % 100UL;
  const uint8_t minutes = (totalSeconds / 60UL) % 60UL;
  const uint8_t seconds = totalSeconds % 60UL;
  const int digitsWidth = 6 * DIGIT_ADVANCE;
  const int colonsWidth = 2 * COLON_ADVANCE;
  const int contentWidth = digitsWidth + colonsWidth + (meridiem ? 16 : 0);
  int x = max(0, (CANVAS_WIDTH - contentWidth) / 2);
  const int y = rowY + 1;
  drawSevenSegmentDigit(x, y, hours / 10); x += DIGIT_ADVANCE;
  drawSevenSegmentDigit(x, y, hours % 10); x += DIGIT_ADVANCE;
  drawDigitalColon(x, y, blinkingColon); x += COLON_ADVANCE;
  drawSevenSegmentDigit(x, y, minutes / 10); x += DIGIT_ADVANCE;
  drawSevenSegmentDigit(x, y, minutes % 10); x += DIGIT_ADVANCE;
  drawDigitalColon(x, y, blinkingColon); x += COLON_ADVANCE;
  drawSevenSegmentDigit(x, y, seconds / 10); x += DIGIT_ADVANCE;
  drawSevenSegmentDigit(x, y, seconds % 10); x += DIGIT_ADVANCE;
  if (meridiem && meridiem[0]) drawStyledText(x, rowY + 4, meridiem, FONT_CLASSIC);
}

void renderClockRow(const Config &snapshot) {
  int hour = currentLocalTime.hour();
  bool isPm = hour >= 12;
  if (!snapshot.use24h) {
    hour %= 12;
    if (hour == 0) hour = 12;
  }

  if (snapshot.topFontStyle == FONT_DIGITAL) {
    const uint32_t seconds = static_cast<uint32_t>(hour) * 3600UL +
                             static_cast<uint32_t>(currentLocalTime.minute()) * 60UL +
                             currentLocalTime.second();
    drawDigitalHms(0, seconds, colonVisible, snapshot.use24h ? nullptr : (isPm ? "PM" : "AM"));
    return;
  }

  char buffer[16];
  const char separator = colonVisible ? ':' : ' ';
  if (snapshot.use24h) {
    snprintf(buffer, sizeof(buffer), "%02d%c%02d%c%02d", hour, separator,
             currentLocalTime.minute(), separator, currentLocalTime.second());
  } else {
    snprintf(buffer, sizeof(buffer), "%02d%c%02d%c%02d %s", hour, separator,
             currentLocalTime.minute(), separator, currentLocalTime.second(), isPm ? "PM" : "AM");
  }
  drawCenteredText(0, buffer, snapshot.topFontStyle);
}

uint32_t bottomTimerSeconds(const Config &snapshot, const TimerState &timerSnapshot) {
  const uint32_t elapsed = timerElapsedSeconds(timerSnapshot);
  if (snapshot.bottomMode == BOTTOM_COUNTDOWN ||
      (snapshot.bottomMode == BOTTOM_TIMER_BOTH && timerSnapshot.countdown)) {
    return elapsed >= timerSnapshot.baseSeconds ? 0 : timerSnapshot.baseSeconds - elapsed;
  }
  return elapsed;
}

// A more attractive date layout: "MON 27 JUL 2026" instead of plain DD/MM/YY.
void renderDateRow(const Config &snapshot) {
  static const char *const WEEKDAY_ABBR[7] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
  static const char *const MONTH_ABBR[12]  = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN",
                                               "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
  char buffer[24];
  const uint8_t weekday = currentLocalTime.dayOfTheWeek() % 7;      // RTClib: 0 = Sunday
  const uint8_t month = static_cast<uint8_t>((currentLocalTime.month() - 1) % 12);
  snprintf(buffer, sizeof(buffer), "%s %02d %s %04d",
           WEEKDAY_ABBR[weekday], currentLocalTime.day(), MONTH_ABBR[month], currentLocalTime.year());
  drawCenteredText(BOTTOM_Y, buffer, effectiveTextStyle(snapshot.bottomFontStyle));
}

void renderDaysLeftRow(const Config &snapshot) {
  char buffer[32];
  snprintf(buffer, sizeof(buffer), "%u DAYS LEFT", static_cast<unsigned int>(snapshot.daysLeft));
  uint8_t style = effectiveTextStyle(snapshot.bottomFontStyle);
  // The 13px Big style is intentionally wide; fall back only when the complete
  // DAYS LEFT phrase would be clipped on the 96-pixel canvas.
  if (textWidth(buffer, style) > CANVAS_WIDTH) style = FONT_CLASSIC;
  drawCenteredText(BOTTOM_Y, buffer, style);
}

void renderBottomRow(const Config &snapshot, const TimerState &timerSnapshot) {
  char buffer[32] = "";
  switch (snapshot.bottomMode) {
    case BOTTOM_OFF:
      return;

    case BOTTOM_COUNTDOWN:
    case BOTTOM_COUNTUP:
    case BOTTOM_TIMER_BOTH: {
      const uint32_t shown = bottomTimerSeconds(snapshot, timerSnapshot);
      if (snapshot.bottomFontStyle == FONT_DIGITAL) {
        drawDigitalHms(BOTTOM_Y, shown, true);
        return;
      }
      const uint32_t hours = shown / 3600UL;
      snprintf(buffer, sizeof(buffer), "%02lu:%02lu:%02lu",
               static_cast<unsigned long>(hours),
               static_cast<unsigned long>((shown % 3600UL) / 60UL),
               static_cast<unsigned long>(shown % 60UL));
      drawCenteredText(BOTTOM_Y, buffer, snapshot.bottomFontStyle);
      return;
    }

    case BOTTOM_DATE:
      renderDateRow(snapshot);
      return;

    case BOTTOM_SCROLL:
      drawStyledText(scrollX, textBaselineY(BOTTOM_Y, effectiveTextStyle(snapshot.bottomFontStyle)), snapshot.scrollText, effectiveTextStyle(snapshot.bottomFontStyle));
      return;

    case BOTTOM_DAYS_LEFT:
      renderDaysLeftRow(snapshot);
      return;
  }
}

void serviceScroll(const Config &snapshot) {
  if (snapshot.bottomMode != BOTTOM_SCROLL) return;
  const bool changedText = strncmp(lastRenderedScrollText, snapshot.scrollText, sizeof(lastRenderedScrollText)) != 0;
  if (scrollResetRequested || changedText || lastRenderedBottomMode != snapshot.bottomMode) {
    scrollResetRequested = false;
    scrollX = CANVAS_WIDTH;
    lastScrollStepMs = millis();
    copyString(lastRenderedScrollText, sizeof(lastRenderedScrollText), snapshot.scrollText);
  }
  if (millis() - lastScrollStepMs >= snapshot.scrollSpeedMs) {
    lastScrollStepMs = millis();
    --scrollX;
    const int width = textWidth(snapshot.scrollText, effectiveTextStyle(snapshot.bottomFontStyle));
    if (scrollX < -width) scrollX = CANVAS_WIDTH;
  }
}

void renderFrame() {
  if (!dmd) return;
  if (millis() - lastRenderMs < 20UL) return;
  lastRenderMs = millis();

  if (identifyUntilMs != 0) {
    if (static_cast<int32_t>(identifyUntilMs - millis()) <= 0) {
      identifyUntilMs = 0;
    } else {
      dmd->clearScreen(true);
      drawCenteredText(0, "PANEL", FONT_BOLD);
      drawCenteredText(BOTTOM_Y, "TEST", FONT_BOLD);
      // Animate a border rather than alternating with an empty frame.
      if (((millis() / 250UL) % 2UL) == 0UL) dmd->drawBox(0, 0, CANVAS_WIDTH - 1, CANVAS_HEIGHT - 1, GRAPHICS_NORMAL);
      // Every drawing call above only touches the back buffer; publish it now
      // that the frame is complete. See the double-buffering note in DMD32.h.
      dmd->swapBuffers();
      return;
    }
  }

  Config snapshot = getConfigSnapshot();
  TimerState timerSnapshot = getTimerSnapshot();
  serviceScroll(snapshot);

  // FLICKER FIX: clearScreen()/renderClockRow()/renderBottomRow() only ever
  // touch the back buffer now (bDMDScreenRAM). The panel-scan task keeps
  // reading the separate front buffer the whole time, so nothing visible
  // changes until swapBuffers() atomically publishes the finished frame --
  // no more blank flash on every refresh.
  dmd->clearScreen(true);
  renderClockRow(snapshot);
  renderBottomRow(snapshot, timerSnapshot);
  dmd->swapBuffers();
  lastRenderedBottomMode = snapshot.bottomMode;
}

// -----------------------------------------------------------------------------
// JSON and web helpers
// -----------------------------------------------------------------------------
void addCommonHeaders(AsyncWebServerResponse *response) {
  response->addHeader("Cache-Control", "no-store");
  response->addHeader("Access-Control-Allow-Origin", "*");
  response->addHeader("Access-Control-Allow-Headers", "Content-Type");
  response->addHeader("Access-Control-Allow-Methods", "GET,POST,OPTIONS");
}

void sendJson(AsyncWebServerRequest *request, int statusCode, JsonDocument &document) {
  String output;
  serializeJson(document, output);
  AsyncWebServerResponse *response = request->beginResponse(statusCode, "application/json", output);
  addCommonHeaders(response);
  request->send(response);
}

void sendError(AsyncWebServerRequest *request, int statusCode, const char *message) {
  StaticJsonDocument<192> document;
  document["ok"] = false;
  document["error"] = message;
  sendJson(request, statusCode, document);
}

void sendOk(AsyncWebServerRequest *request, const char *message = nullptr) {
  StaticJsonDocument<192> document;
  document["ok"] = true;
  if (message) document["message"] = message;
  sendJson(request, 200, document);
}

// -----------------------------------------------------------------------------
// Optional admin PIN
// Enterprise sites often want to stop guests on the same Wi-Fi from being able
// to change the clock. When cfg.adminPin is empty (the default), every request
// is allowed, exactly as before. Once a PIN is set, state-changing requests
// must include it in an "X-Admin-Pin" header. Read-only endpoints (GET
// /api/settings, /api/status, /api/health) stay open since they leak no secret
// and the web UI needs them to render before the person has entered a PIN.
// -----------------------------------------------------------------------------
bool checkAuth(AsyncWebServerRequest *request) {
  Config snapshot = getConfigSnapshot();
  if (strlen(snapshot.adminPin) == 0) return true;
  const AsyncWebHeader *header = request->getHeader("X-Admin-Pin");
  if (header && header->value() == String(snapshot.adminPin)) return true;
  sendError(request, 401, "Admin PIN required or incorrect.");
  return false;
}

void populateSettingsJson(JsonDocument &document) {
  Config snapshot = getConfigSnapshot();
  document["ssid"] = snapshot.wifiSsid;
  document["timezoneId"] = snapshot.timezoneId;
  document["utcOffsetMinutes"] = snapshot.utcOffsetMinutes;
  document["use24h"] = snapshot.use24h;
  document["brightness"] = snapshot.brightness;
  document["blinkColon"] = snapshot.blinkColon;
  document["bottomMode"] = snapshot.bottomMode;
  document["topFontStyle"] = snapshot.topFontStyle;
  document["bottomFontStyle"] = snapshot.bottomFontStyle;
  document["scrollSpeedMs"] = snapshot.scrollSpeedMs;
  document["scrollText"] = snapshot.scrollText;
  document["buzzerEnabled"] = snapshot.buzzerEnabled;
  document["daysLeft"] = snapshot.daysLeft;
  document["apActive"] = apActive;
  document["apMode"] = !staConnected; // Backward-compatible field.
  document["staConnected"] = staConnected;
  document["wifiConnecting"] = wifiConnecting;
  document["wifiState"] = wifiStateName(snapshot);
  document["wifiMessage"] = wifiLastMessage;
  document["adminPinSet"] = strlen(snapshot.adminPin) > 0; // Never send the PIN itself back.
  document["firmwareVersion"] = FIRMWARE_VERSION;
}

void populateStatusJson(JsonDocument &document) {
  Config configSnapshot = getConfigSnapshot();
  TimerState timerSnapshot = getTimerSnapshot();
  document["h"] = currentLocalTime.hour();
  document["m"] = currentLocalTime.minute();
  document["s"] = currentLocalTime.second();
  document["day"] = currentLocalTime.day();
  document["month"] = currentLocalTime.month();
  document["year"] = currentLocalTime.year();
  document["timeSource"] = static_cast<uint8_t>(activeTimeSource);
  document["timeSourceName"] = timeSourceName(activeTimeSource);
  document["gpsFix"] = gpsTimeValid;
  document["gpsRmcStatus"] = gpsRmcStatus == 'A' ? "A" : "V";
  document["gpsRmcActive"] = gpsRmcFixActive;
  document["gpsEver"] = gpsTimeEverValid;
  document["ntpValid"] = ntpTimeValid;
  document["rtcValid"] = rtcAvailable;
  document["ntpGpsDeltaSeconds"] = ntpGpsDeltaSeconds;
  document["timerRunning"] = timerSnapshot.running;
  document["bottomMode"] = configSnapshot.bottomMode;
  document["timerElapsed"] = timerElapsedSeconds(timerSnapshot);
  document["timerBase"] = timerSnapshot.baseSeconds;
  document["timerCountdown"] = timerSnapshot.countdown;
  document["daysLeft"] = configSnapshot.daysLeft;
  document["brightness"] = configSnapshot.brightness;
  document["use24h"] = configSnapshot.use24h;
  document["staConnected"] = staConnected;
  document["wifiConnecting"] = wifiConnecting;
  document["wifiState"] = wifiStateName(configSnapshot);
  document["wifiMessage"] = wifiLastMessage;
  document["wifiStatus"] = wifiStatusName(WiFi.status());
  document["wifiStatusCode"] = static_cast<int>(WiFi.status());
  document["wifiTargetSsid"] = configSnapshot.wifiSsid;
  document["wifiConnectedSsid"] = staConnected ? WiFi.SSID() : "";
  document["wifiAttemptCount"] = wifiAttemptCount;
  document["wifiAttemptSeconds"] = lastWifiAttemptMs == 0 ? 0 : (millis() - lastWifiAttemptMs) / 1000UL;
  const uint32_t retryElapsed = millis() - lastWifiAttemptMs;
  document["wifiRetryInSeconds"] = (!staConnected && !wifiConnecting && strlen(configSnapshot.wifiSsid) > 0 && retryElapsed < WIFI_RETRY_INTERVAL_MS)
      ? (WIFI_RETRY_INTERVAL_MS - retryElapsed + 999UL) / 1000UL : 0;
  document["wifiRssi"] = staConnected ? WiFi.RSSI() : 0;
  document["staIp"] = staConnected ? WiFi.localIP().toString() : "";
  document["apActive"] = apActive;
  document["apSsid"] = AP_SSID;
  document["apIp"] = apActive ? WiFi.softAPIP().toString() : "";
  document["uptime"] = millis() / 1000UL;
  document["buzzerEnabled"] = configSnapshot.buzzerEnabled;
  document["buzzerActive"] = buzzerActive;
  document["revision"] = stateRevision;
  document["deviceMillis"] = millis();
  document["firmwareVersion"] = FIRMWARE_VERSION;
}

bool jsonStringFits(JsonObject &object, const char *key, size_t maximumLength) {
  if (!object.containsKey(key)) return true;
  const char *value = object[key] | "";
  return strlen(value) <= maximumLength;
}

void setupApi() {
  server.on("/api/settings", HTTP_GET, [](AsyncWebServerRequest *request) {
    StaticJsonDocument<2048> document;
    populateSettingsJson(document);
    sendJson(request, 200, document);
  });

  AsyncCallbackJsonWebHandler *settingsHandler = new AsyncCallbackJsonWebHandler(
    "/api/settings", [](AsyncWebServerRequest *request, JsonVariant &json) {
      if (!json.is<JsonObject>()) {
        sendError(request, 400, "JSON object required.");
        return;
      }
      if (!checkAuth(request)) return;
      JsonObject object = json.as<JsonObject>();
      if (!jsonStringFits(object, "ssid", 32) || !jsonStringFits(object, "pass", 64) ||
          !jsonStringFits(object, "timezoneId", 23) || !jsonStringFits(object, "scrollText", MAX_SCROLL_TEXT) ||
          !jsonStringFits(object, "adminPin", MAX_ADMIN_PIN)) {
        sendError(request, 400, "One or more text fields exceed their maximum length.");
        return;
      }

      bool wifiChanged = false;
      bool resetTimer = false;
      bool brightnessChanged = false;
      bool scrollChanged = false;
      bool daysLeftChanged = false;
      uint8_t newBrightness = 60;

      if (!lockState()) {
        sendError(request, 503, "Device state is busy. Try again.");
        return;
      }

      if (object.containsKey("ssid")) {
        const char *newSsid = object["ssid"] | "";
        wifiChanged = strcmp(cfg.wifiSsid, newSsid) != 0;
        copyString(cfg.wifiSsid, sizeof(cfg.wifiSsid), newSsid);
      }
      if (object.containsKey("pass")) {
        const char *newPass = object["pass"] | "";
        wifiChanged = wifiChanged || strcmp(cfg.wifiPass, newPass) != 0;
        copyString(cfg.wifiPass, sizeof(cfg.wifiPass), newPass);
      }
      if (object.containsKey("timezoneId")) copyString(cfg.timezoneId, sizeof(cfg.timezoneId), object["timezoneId"] | "UTC");
      if (object.containsKey("utcOffsetMinutes")) cfg.utcOffsetMinutes = static_cast<int16_t>(max(-720, min(840, object["utcOffsetMinutes"].as<int>())));
      if (object.containsKey("use24h")) cfg.use24h = object["use24h"].as<bool>();
      if (object.containsKey("brightness")) {
        cfg.brightness = clampU8(object["brightness"].as<int>(), 5, 100);
        newBrightness = cfg.brightness;
        brightnessChanged = true;
      }
      if (object.containsKey("blinkColon")) cfg.blinkColon = object["blinkColon"].as<bool>();
      if (object.containsKey("topFontStyle")) cfg.topFontStyle = clampU8(object["topFontStyle"].as<int>(), FONT_CLASSIC, FONT_ELEGANT);
      if (object.containsKey("bottomFontStyle")) {
        cfg.bottomFontStyle = clampU8(object["bottomFontStyle"].as<int>(), FONT_CLASSIC, FONT_ELEGANT);
        scrollChanged = true;
      }
      if (object.containsKey("scrollSpeedMs")) cfg.scrollSpeedMs = clampU16(object["scrollSpeedMs"].as<int>(), 20, 250);
      if (object.containsKey("scrollText")) {
        copyString(cfg.scrollText, sizeof(cfg.scrollText), object["scrollText"] | "");
        scrollChanged = true;
      }
      if (object.containsKey("buzzerEnabled")) cfg.buzzerEnabled = object["buzzerEnabled"].as<bool>();
      if (object.containsKey("daysLeft")) {
        cfg.daysLeft = clampU16(object["daysLeft"].as<int>(), 0, 9999);
        daysLeftChanged = true;
      }
      // Mirrors the Wi-Fi password UX: a blank adminPin field means "leave it
      // as-is" so the browser that just set the PIN doesn't need to resend it
      // on every subsequent save. Clearing it is a deliberate separate action.
      if (object.containsKey("adminPin")) {
        const char *newPin = object["adminPin"] | "";
        if (strlen(newPin) > 0) copyString(cfg.adminPin, sizeof(cfg.adminPin), newPin);
      }
      if (object["clearAdminPin"] | false) cfg.adminPin[0] = '\0';
      if (object.containsKey("bottomMode")) {
        uint8_t newMode = clampU8(object["bottomMode"].as<int>(), BOTTOM_OFF, BOTTOM_DAYS_LEFT);
        if (newMode == BOTTOM_UNUSED_5) newMode = BOTTOM_OFF;
        resetTimer = newMode != cfg.bottomMode && (newMode == BOTTOM_COUNTDOWN || newMode == BOTTOM_COUNTUP || newMode == BOTTOM_TIMER_BOTH ||
                     cfg.bottomMode == BOTTOM_COUNTDOWN || cfg.bottomMode == BOTTOM_COUNTUP || cfg.bottomMode == BOTTOM_TIMER_BOTH);
        cfg.bottomMode = newMode;
        scrollChanged = true;
      }
      sanitizeConfig(cfg);

      if (resetTimer) {
        timerState.running = false;
        timerState.elapsedBeforeStartMs = 0;
        timerState.countdown = cfg.bottomMode != BOTTOM_COUNTUP;
      }
      ++stateRevision;
      unlockState();

      if (brightnessChanged) setDisplayBrightness(newBrightness);
      if (scrollChanged) scrollResetRequested = true;
      // Begin from the current local calendar date. Persist this critical value
      // immediately so Apply can never cause an extra decrement after reboot.
      if (daysLeftChanged) {
        daysLeftLastLocalDay = completedDaysLeftRolloverDay();
        saveDaysLeftStateImmediately();
      }
      // Other settings remain deferred/debounced; DAYS LEFT is the intentional
      // exception because it must survive an immediate reboot.
      configSaveRequestedAtMs = millis();
      configSaveRequested = true;
      if (wifiChanged) {
        Config wifiSnapshot = getConfigSnapshot();
        wifiReconnectRequested = true;
        staConnected = false;
        wifiConnecting = strlen(wifiSnapshot.wifiSsid) > 0;
        if (wifiConnecting) {
          setWifiState("connecting");
          setWifiMessage("Wi-Fi details saved; reconnecting now");
        } else {
          setWifiState("not_configured");
          setWifiMessage("No station network is configured; use the setup hotspot");
        }
      }
      statusPushRequested = true;
      sendOk(request, "Settings updated.");
    });
  server.addHandler(settingsHandler);

  AsyncCallbackJsonWebHandler *timerHandler = new AsyncCallbackJsonWebHandler(
    "/api/timer", [](AsyncWebServerRequest *request, JsonVariant &json) {
      if (!json.is<JsonObject>()) {
        sendError(request, 400, "JSON object required.");
        return;
      }
      if (!checkAuth(request)) return;
      JsonObject object = json.as<JsonObject>();
      const String action = object["action"] | "";
      if (!lockState()) {
        sendError(request, 503, "Timer state is busy. Try again.");
        return;
      }
      // BUGFIX: this gate used to run against a snapshot taken *before* the lock
      // was acquired, so a settings change landing in between could act on a
      // stale bottomMode. Check the live config now that we actually hold it.
      if (cfg.bottomMode != BOTTOM_COUNTDOWN && cfg.bottomMode != BOTTOM_COUNTUP && cfg.bottomMode != BOTTOM_TIMER_BOTH) {
        unlockState();
        sendError(request, 409, "Select Countdown or Count up in Settings first.");
        return;
      }
      Config configSnapshot = cfg;

      // Any deliberate timer action from the user silences an in-progress
      // completion alarm immediately, rather than waiting out the pattern.
      silenceBuzzer();

      if (action == "setCountdown") {
        const uint32_t seconds = min(static_cast<uint32_t>(MAX_COUNT_SECONDS), object["seconds"].as<uint32_t>());
        timerState.running = false;
        timerState.countdown = true;
        timerState.baseSeconds = seconds;
        timerState.elapsedBeforeStartMs = 0;
      } else if (action == "selectCountdown") {
        if (configSnapshot.bottomMode != BOTTOM_TIMER_BOTH) {
          unlockState();
          sendError(request, 409, "Combined timer mode is not selected.");
          return;
        }
        timerState.running = false;
        timerState.countdown = true;
        timerState.baseSeconds = 0;
        timerState.elapsedBeforeStartMs = 0;
      } else if (action == "selectCountup") {
        if (configSnapshot.bottomMode != BOTTOM_TIMER_BOTH) {
          unlockState();
          sendError(request, 409, "Combined timer mode is not selected.");
          return;
        }
        timerState.running = false;
        timerState.countdown = false;
        timerState.baseSeconds = 0;
        timerState.elapsedBeforeStartMs = 0;
      } else if (action == "start") {
        if (configSnapshot.bottomMode == BOTTOM_COUNTDOWN) timerState.countdown = true;
        if (configSnapshot.bottomMode == BOTTOM_COUNTUP) timerState.countdown = false;
        if (timerState.countdown && timerState.baseSeconds == 0) {
          unlockState();
          sendError(request, 400, "Countdown duration must be greater than zero.");
          return;
        }
        if (!timerState.running) {
          if (timerState.countdown && timerState.elapsedBeforeStartMs >= timerState.baseSeconds * 1000UL) {
            timerState.elapsedBeforeStartMs = 0;
          }
          timerState.startedAtMs = millis();
          timerState.running = true;
        }
      } else if (action == "stop") {
        if (timerState.running) {
          timerState.elapsedBeforeStartMs += millis() - timerState.startedAtMs;
          timerState.running = false;
        }
      } else if (action == "reset") {
        timerState.running = false;
        timerState.elapsedBeforeStartMs = 0;
        timerState.baseSeconds = 0;
        if (configSnapshot.bottomMode == BOTTOM_COUNTDOWN) timerState.countdown = true;
        if (configSnapshot.bottomMode == BOTTOM_COUNTUP) timerState.countdown = false;
      } else {
        unlockState();
        sendError(request, 400, "Unsupported timer action.");
        return;
      }
      ++stateRevision;
      unlockState();
      statusPushRequested = true;
      sendOk(request);
    });
  server.addHandler(timerHandler);

  server.on("/api/status", HTTP_GET, [](AsyncWebServerRequest *request) {
    StaticJsonDocument<2560> document;
    populateStatusJson(document);
    sendJson(request, 200, document);
  });

  server.on("/api/health", HTTP_GET, [](AsyncWebServerRequest *request) {
    StaticJsonDocument<256> document;
    document["ok"] = true;
    document["uptime"] = millis() / 1000UL;
    document["timeSource"] = timeSourceName(activeTimeSource);
    document["staConnected"] = staConnected;
    document["apActive"] = apActive;
    sendJson(request, 200, document);
  });

  // Wi-Fi network scan, used by the "Scan for networks" button in the UI so
  // people don't have to type an SSID by hand. This blocks for a couple of
  // seconds while the radio scans; that's fine here since ESPAsyncWebServer
  // services requests on its own task and this handler only runs when someone
  // taps the button.
  server.on("/api/wifi/scan", HTTP_GET, [](AsyncWebServerRequest *request) {
    if (!checkAuth(request)) return;
    int found = WiFi.scanComplete();
    StaticJsonDocument<4096> document;

    if (found == -2) { // No scan has been started yet.
      WiFi.scanNetworks(true, true);
      document["scanning"] = true;
      document["message"] = "Wi-Fi scan started";
      sendJson(request, 202, document);
      return;
    }
    if (found == -1) { // Async scan still running.
      document["scanning"] = true;
      document["message"] = "Wi-Fi scan in progress";
      sendJson(request, 202, document);
      return;
    }

    document["scanning"] = false;
    JsonArray networks = document["networks"].to<JsonArray>();
    const int limit = found > 20 ? 20 : max(0, found);
    for (int i = 0; i < limit; ++i) {
      JsonObject network = networks.createNestedObject();
      network["ssid"] = WiFi.SSID(i);
      network["rssi"] = WiFi.RSSI(i);
      network["secure"] = WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
    }
    WiFi.scanDelete();
    sendJson(request, 200, document);
  });

  // Flashes a bold "PANEL TEST" pattern on the display for a few seconds so an
  // installer working through a bank of identical units can tell which
  // physical panel they're looking at.
  server.on("/api/identify", HTTP_POST, [](AsyncWebServerRequest *request) {
    if (!checkAuth(request)) return;
    identifyUntilMs = millis() + 5000UL;
    statusPushRequested = true;
    sendOk(request, "Identify pattern shown for 5 seconds.");
  });

  server.on("/api/reboot", HTTP_POST, [](AsyncWebServerRequest *request) {
    if (!checkAuth(request)) return;
    sendOk(request, "Rebooting...");
    rebootAtMs = millis() + 400UL; // Give the response time to flush first.
  });

  server.on("/api/settings", HTTP_OPTIONS, [](AsyncWebServerRequest *request) { sendOk(request); });
  server.on("/api/timer", HTTP_OPTIONS, [](AsyncWebServerRequest *request) { sendOk(request); });
  server.on("/api/identify", HTTP_OPTIONS, [](AsyncWebServerRequest *request) { sendOk(request); });
  server.on("/api/reboot", HTTP_OPTIONS, [](AsyncWebServerRequest *request) { sendOk(request); });
}

void pushStatus() {
  StaticJsonDocument<2560> document;
  populateStatusJson(document);
  String output;
  serializeJson(document, output);
  ws.textAll(output);
}

// -----------------------------------------------------------------------------
// Setup and main loop
// -----------------------------------------------------------------------------
void configureDmdTimer() {
#if !ENABLE_DMD_REFRESH
  Serial.println("DMD refresh disabled for no-panel/AP test.");
  return;
#else
  // Give row scanning modest priority over the normal loop task so Wi-Fi,
  // web-server and filesystem activity cannot introduce visible refresh gaps.
  // Priority 3 remains below critical system tasks and preserves networking.
  BaseType_t created = xTaskCreatePinnedToCore(
      dmdScanTask, "dmdScan", 4096, nullptr, 3, &dmdScanTaskHandle, 1);
  if (created != pdPASS || dmdScanTaskHandle == nullptr) {
    Serial.println("ERROR: DMD scan task creation failed.");
    dmdScanTaskHandle = nullptr;
    return;
  }

#if ESP_ARDUINO_VERSION_MAJOR >= 3
  dmdTimer = timerBegin(1000000);
  if (!dmdTimer) {
    Serial.println("ERROR: DMD timer creation failed.");
    vTaskDelete(dmdScanTaskHandle);
    dmdScanTaskHandle = nullptr;
    return;
  }
  timerAttachInterrupt(dmdTimer, &triggerScan);
  timerAlarm(dmdTimer, DMD_SCAN_PERIOD_US, true, 0);
#else
  dmdTimer = timerBegin(0, 80, true);
  if (!dmdTimer) {
    Serial.println("ERROR: DMD timer creation failed.");
    vTaskDelete(dmdScanTaskHandle);
    dmdScanTaskHandle = nullptr;
    return;
  }
  timerAttachInterrupt(dmdTimer, &triggerScan, true);
  timerAlarmWrite(dmdTimer, DMD_SCAN_PERIOD_US, true);
  timerAlarmEnable(dmdTimer);
#endif
#endif
}


void freezeGuardTask(void *parameter) {
  // Independent recovery guard. If loop() stops making progress for 12 s,
  // restart instead of leaving a permanently frozen display and web server.
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(3000));
    const uint32_t heartbeat = loopHeartbeatMs;
    if (heartbeat != 0 && millis() - heartbeat > 12000UL) {
      Serial.println("FREEZE-GUARD: loop stalled; restarting");
      delay(100);
      ESP.restart();
    }
  }
}

void configureWatchdog() {
  // Arduino-ESP32 manages the task watchdog internally. This firmware does
  // not initialize, register, or manually reset it. Calling
  // esp_task_wdt_reset() without registering loopTask causes repeated
  // "task not found" errors.
  Serial.println("BOOT: watchdog managed by Arduino core");
}

void setupWebServer() {
  setupApi();

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(LittleFS, "/settings.html", "text/html");
  });
  server.on("/control", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(LittleFS, "/control.html", "text/html");
  });

  // Common captive-portal probes.
  server.on("/generate_204", HTTP_GET, [](AsyncWebServerRequest *request) { request->redirect("/"); });
  server.on("/hotspot-detect.html", HTTP_GET, [](AsyncWebServerRequest *request) { request->redirect("/"); });
  server.on("/fwlink", HTTP_GET, [](AsyncWebServerRequest *request) { request->redirect("/"); });

  server.serveStatic("/", LittleFS, "/");
  server.onNotFound([](AsyncWebServerRequest *request) {
    if (request->method() == HTTP_GET) request->redirect("/");
    else sendError(request, 404, "Endpoint not found.");
  });

  ws.onEvent([](AsyncWebSocket *, AsyncWebSocketClient *, AwsEventType,
                void *, uint8_t *, size_t) {
    // Push-only status channel. No client commands are accepted over WebSocket.
  });
  server.addHandler(&ws);
  server.begin();
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println();
  Serial.println("BOOT: setup entered");
  Serial.printf("BOOT: reset reason=%d, free heap=%u, min heap=%u, PSRAM=%u\n",
                static_cast<int>(esp_reset_reason()),
                ESP.getFreeHeap(), ESP.getMinFreeHeap(), ESP.getPsramSize());

  stateMutex = xSemaphoreCreateMutex();
  if (!stateMutex) Serial.println("ERROR: state mutex creation failed.");
  prefsMutex = xSemaphoreCreateMutex();
  if (!prefsMutex) Serial.println("ERROR: preferences mutex creation failed.");

  loadConfig();
  setDisplayBrightness(cfg.brightness);

#if USE_STATUS_LED
  pinMode(PIN_STATUS_LED, OUTPUT);
  digitalWrite(PIN_STATUS_LED, LOW);
#endif

  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);

  compileFallbackEpoch = DateTime(F(__DATE__), F(__TIME__)).unixtime();
  compileFallbackCapturedAtMs = millis();

  // Start the permanent setup hotspot before optional hardware initialization.
  Serial.println("BOOT: starting Wi-Fi AP");
  setupWifi();
  Serial.print("BOOT: AP start result = ");
  Serial.println(apActive ? "SUCCESS" : "FAILED");
  Serial.print("BOOT: AP IP = ");
  Serial.println(WiFi.softAPIP());

  if (!LittleFS.begin(true)) {
    Serial.println("ERROR: LittleFS mount failed; web pages will be unavailable.");
  } else {
    Serial.println("BOOT: LittleFS mounted");
  }

  setupWebServer();
  Serial.println("BOOT: web server started");

  // Optional peripherals are allowed to be absent.
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  rtcAvailable = rtc.begin();
  if (rtcAvailable && !rtc.isrunning()) rtc.adjust(DateTime(compileFallbackEpoch));

  // GPS is receive-only: GPS module TX -> ESP32 GPIO4. No ESP32 TX pin is allocated.
  GPSSerial.begin(GPS_BAUD, SERIAL_8N1, PIN_GPS_RX, -1);

 
  dmd = new DMD(PANELS_WIDE, PANELS_HIGH);
  if (!dmd) {
    Serial.println("ERROR: DMD allocation failed; display output disabled.");
  } else {
    dmd->selectFont(SystemFont5x7);
    resolveTime();
    renderFrame();          // Publish a complete first frame before scanning begins.
    configureDmdTimer();
  }

  configureWatchdog();
  xTaskCreatePinnedToCore(freezeGuardTask, "freezeGuard", 3072, nullptr, 1, &freezeGuardTaskHandle, 0);
  if (!dmd) resolveTime();

  Serial.println("Infra Digitech P10 Clock started.");
  Serial.print("Setup hotspot: ");
  Serial.print(AP_SSID);
  Serial.print(" / ");
  Serial.println(WiFi.softAPIP());
}

void loop() {
  loopHeartbeatMs = millis();
  if (rebootAtMs != 0 && static_cast<int32_t>(millis() - rebootAtMs) >= 0) {
    ESP.restart();
  }
  if (apActive) dnsServer.processNextRequest();

  // Save settings only after commands have settled. Multiple slider/button
  // updates within 1.5 seconds become one flash write.
  if (configSaveRequested && millis() - configSaveRequestedAtMs >= 3000UL) {
    configSaveRequested = false;
    // Never suspend the display task here. vTaskSuspend() can stop it while it
    // owns the DMD buffer mutex, after which renderFrame()->swapBuffers() can
    // wait forever. NVS is committed normally while the scan task continues.
    saveConfig();
    Serial.printf("SETTINGS: saved safely, heap=%u\n", ESP.getFreeHeap());
  }

  serviceWifi();
  serviceApHealth();
  configureNtpIfNeeded();
  feedGps();
  resolveTime();
  serviceDaysLeftRollover();
  serviceTimerCompletion();
  serviceBuzzer();

  Config snapshot = getConfigSnapshot();
  static uint32_t lastColonToggleMs = 0;
  if (snapshot.blinkColon) {
    if (millis() - lastColonToggleMs >= 500UL) {
      lastColonToggleMs = millis();
      colonVisible = !colonVisible;
    }
  } else {
    colonVisible = true;
  }

  renderFrame();

  // Avoid repeatedly allocating a ~2.5 KB JSON String when nobody is viewing
  // the web page. A 2-second live update is sufficient and greatly reduces
  // long-term heap fragmentation in AsyncWebServer/WebSocket operation.
  if (ws.count() > 0 && (statusPushRequested || millis() - lastWsPushMs >= 2000UL)) {
    statusPushRequested = false;
    lastWsPushMs = millis();
    pushStatus();
#if USE_STATUS_LED
    digitalWrite(PIN_STATUS_LED, activeTimeSource == SOURCE_GPS ? HIGH : LOW);
#endif
  }

  if (millis() - lastWsCleanupMs >= 10000UL) {
    lastWsCleanupMs = millis();
    ws.cleanupClients();
  }

  if (millis() - lastHeapLogMs >= HEALTH_LOG_INTERVAL_MS) {
    lastHeapLogMs = millis();
    Serial.printf("HEALTH: uptime=%lus heap=%u minHeap=%u largest=%u AP=%s stations=%u\n",
                  millis() / 1000UL, ESP.getFreeHeap(), ESP.getMinFreeHeap(),
                  heap_caps_get_largest_free_block(MALLOC_CAP_8BIT),
                  apActive ? "ON" : "OFF", WiFi.softAPgetStationNum());
  }

  delay(2);
}