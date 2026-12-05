
/*
  INFRA DIGITECH - STM32F103C8T6 GPS MASTER CLOCK
  SIM28ML GPS + RA-02 SX1278 LoRa TX + ILI9341 TFT

  FIXES (this version):
  1. ROOT CAUSE of "1-2 s fast": the staged LoRa sync time (hh:mm:00) was
     applied on the PPS tick of second :59 instead of :00, so the display
     showed :00 one second early and stayed one second ahead.
     The staged/pending sync is REMOVED.
  2. Display time is now computed on every software-PPS tick directly from the
     last valid GPS time:  display = GPS time + (ticks since that GPS time).
     It re-aligns to GPS every second, so it cannot drift or jump.
  3. GPS time is associated with the tick count at the START of its NMEA burst,
     so a late RMC can never be assigned to the wrong second.
  4. Display is refreshed immediately at the :59 tick even while the LoRa
     packet is being sent (it no longer freezes until TX finishes).
  5. Only changed time fields are redrawn (no flicker).
*/

#include <Arduino.h>
#include <SPI.h>
#include <LoRa.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <string.h>
#include <stdlib.h>

// ---------------- USER SETTINGS ----------------
const int TRANSMIT_INTERVAL_MINUTES = 1;
const float FIRE_BEFORE_00_MS = 1559.0;   // master starts TX at :58.441; boosters+clocks act at +700 ms = :59.141

const unsigned long GPS_ACQUIRE_TIMEOUT_MS = 30UL * 60UL * 1000UL;
const unsigned long PPS_FAIL_TIMEOUT_MS = 5000UL;
const unsigned long HEALTH_REPORT_INTERVAL_MS = 30000UL;
const unsigned long LORA_RETRY_INTERVAL_MS = 1000UL;
const unsigned long GPS_RETRY_INTERVAL_MS = 1000UL;

// Delay between the true GPS second and the first NMEA byte of the burst.
// Display LATE  by a fraction of a second -> increase this value.
// Display EARLY by a fraction of a second -> decrease this value.
#define NMEA_START_DELAY_MS 100UL

const float TARGET_SEC_FLOAT =
  60.0 - (FIRE_BEFORE_00_MS / 1000.0);

const int PPS_TARGET_SEC = (int)TARGET_SEC_FLOAT;
const int GPS_TRIGGER_SEC = PPS_TARGET_SEC - 1;

const unsigned long WAIT_TIME_MICROS =
  (unsigned long)((TARGET_SEC_FLOAT - PPS_TARGET_SEC) * 1000000.0);

// ---------------- PIN DEFINITIONS ----------------
#define LORA_SS       PB12
#define LORA_RESET    PB0
#define LORA_DIO0     PA1
#define LORA_FREQ     433E6
#define LORA_SYNCWORD 0xF3
#define LORA_TX_POWER 17      // dBm, RA-02 PA_BOOST pin: valid 2..20
#define LORA_SF         7
#define LORA_BW         125E3
#define LORA_CR_DENOM   5

#define SX_REG_SYNCWORD 0x39
#define SX_REG_VERSION  0x42

#define TFT_CS  PA4
#define TFT_DC  PB10
#define TFT_RST PB1

SPIClass SPI_TFT(PB15, PB14, PB13);
Adafruit_ILI9341 tft(&SPI_TFT, TFT_DC, TFT_CS, TFT_RST);

#define GPS_PORT Serial1
#define GPS_BAUD 9600

#define BG_WHITE      0xFFFF
#define TIME_CHARCOAL 0x3186
#define BRAND_BLUE    0x0193
#define WARN_CRIMSON  0xC800
#define OK_GREEN      0x05E0
#define LIGHT_GREY    0xDEFB

// ---------------- TFT LOGO ----------------
#define LOGO_WIDTH  80
#define LOGO_HEIGHT 29

const unsigned char digitech_logo[] PROGMEM = {
  0x00, 0x00, 0x00, 0x0F, 0xFF, 0xFF, 0xF0, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x03, 0xFF, 0xFF, 0xFF, 0xFF, 0xC0, 0x00, 0x00,
  0x00, 0x00, 0x7F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFE, 0x00, 0x00,
  0x00, 0x07, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xE0, 0x00,
  0x00, 0x1F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xF8, 0x00,
  0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00,
  0x03, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xC0,
  0x07, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xE0,
  0x1F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xF8,
  0x3F, 0xC3, 0xFF, 0xFF, 0xFF, 0x80, 0x7F, 0xFF, 0xFF, 0xFC,
  0x7F, 0xC6, 0xFF, 0xFF, 0xFF, 0xB3, 0x7F, 0xFF, 0xFF, 0xFE,
  0x7F, 0xE6, 0x7F, 0xFF, 0xFF, 0xB3, 0x7F, 0xFF, 0xFF, 0xFE,
  0xFF, 0xE7, 0x73, 0xA6, 0x3F, 0xB3, 0x66, 0x6D, 0x33, 0xFF,
  0xFF, 0xE7, 0x37, 0x77, 0x7F, 0xF3, 0xE7, 0x4D, 0xBB, 0xFF,
  0xFF, 0xE7, 0x37, 0x7F, 0x7F, 0xF3, 0xE7, 0xDF, 0xB3, 0xFF,
  0xFF, 0xE7, 0x77, 0x7F, 0x70, 0xF3, 0xE1, 0xDF, 0x93, 0xFF,
  0xFF, 0xE7, 0x77, 0x67, 0x7F, 0xF3, 0xE7, 0xDF, 0xBB, 0xFF,
  0x7F, 0xEE, 0x77, 0x77, 0x7F, 0xF3, 0xE7, 0x5D, 0xBB, 0xFE,
  0x7F, 0xC6, 0xF3, 0x67, 0x7F, 0xF3, 0xE7, 0x4D, 0x33, 0xFE,
  0x3F, 0xFB, 0xFF, 0x9F, 0xFF, 0xED, 0xFE, 0xE3, 0xFF, 0xFC,
  0x1F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xF8,
  0x07, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xE0,
  0x03, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xC0,
  0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00,
  0x00, 0x1F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xF8, 0x00,
  0x00, 0x07, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xE0, 0x00,
  0x00, 0x00, 0x7F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFE, 0x00, 0x00,
  0x00, 0x00, 0x03, 0xFF, 0xFF, 0xFF, 0xFF, 0xC0, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x0F, 0xFF, 0xFF, 0xF0, 0x00, 0x00, 0x00,
};

// ---------------- SYSTEM STATE ----------------
enum SystemState {
  BOOT_SPLASH,
  LORA_INITIALIZING,
  GPS_ACQUIRING,
  RUNNING,
  SYSTEM_FAILED
};

SystemState systemState = BOOT_SPLASH;

// Display clock: updated only by PPS or staged synchronization.
int hh = 0;
int mm = 0;
int ss = 0;

// GPS clock: updated by valid RMC sentences.
int gpsHh = 0;
int gpsMm = 0;
int gpsSs = 0;

bool gpsClockValid = false;

bool timeInitialized = false;
bool gpsOK = false;
bool txOK = false;

bool loraInitialized = false;
bool loraEverOk = false;
bool loraFaultActive = false;

bool gpsFaultActive = false;
bool gpsFailurePending = false;

unsigned long gpsFailurePendingSince = 0;

char currentFailureReason[20] = "";

unsigned long loraInitStarted = 0;
unsigned long lastPpsReceived = 0;
unsigned long clockTickAnchorMs = 0;

bool clockTimerArmed = false;

const unsigned long CLOCK_TICK_MS = 1000UL;
const unsigned long PPS_PHASE_CORRECTION_THRESHOLD_MS = 120UL;
const unsigned long PPS_DISPLAY_FAIL_TIMEOUT_MS = 5000UL;
const unsigned long GPS_FAILURE_GRACE_MS = 5000UL;

bool healthBoxDrawn = false;
char currentDisplayedTime[9] = "";

// GPS base time (seconds of day, IST) and the software-PPS tick it belongs to.
long gpsBaseSecOfDay = 0;
unsigned long gpsBaseTick = 0;
bool gpsBaseValid = false;
unsigned long ticksAtBurstStart = 0;

// ---------------- GPS / SOFTWARE PPS STATE ----------------
volatile unsigned long ppsCounter = 0;
volatile unsigned long ppsMicros = 0;

bool ppsLocked = false;

unsigned long nextTickMicros = 0;
unsigned long burstStartMicros = 0;
unsigned long lastByteMicros = 0;

unsigned long handledPpsCounter = 0;
unsigned long lastPpsMillis = 0;

bool gpsTimeAcquired = false;
bool gpsFailed = false;
bool firstTransmitDone = false;

unsigned long gpsAcquireStarted = 0;
unsigned long lastHealthReport = 0;
unsigned long lastGpsRetry = 0;

bool recoveringGps = false;
bool gpsRecoveryPending = false;

int lastTransmitMinuteOfDay = -1;

char preparedMessage[7];
char nmea[100];

uint8_t nmeaLen = 0;
bool nmeaOverflow = false;

unsigned long lastNmeaMillis = 0;
unsigned long lastValidRmcMillis = 0;
unsigned long rmcPpsCount = 0;

unsigned long lastLoraRetry = 0;

uint8_t loraSyncExpected = 0;

// ---------------- FORWARD DECLARATIONS ----------------
void drawHealthStatusBox();
void formatAndDisplayTime();
void updateTimeDisplay(const char *newTime);
void drawStaticUI();
void enterGpsAcquiringMode();
void enterRunningMode();
void showSystemFailure(const char *reason);
void refreshHealthStatusBox();
void updateIntegratedHealth();
void servicePseudoPps();
void handleNewPps();
bool gpsDrain();
bool gpsHasValidTime();
bool gpsTimeFreshForNextPps();
void serviceLoraRecovery(bool forceNow = false);
void reportHealth(bool forceReport = false);
void incrementOneSecond();
void convertToIST(int &hours, int &minutes);
bool processNmea(char *s);
bool initializeGpsHardware();
void sendRecoverySyncForNextPps();
bool sendScheduledPacket();

// ---------------- TFT FUNCTIONS ----------------
void drawDigiTechLogo(int x, int y) {
  tft.drawBitmap(
    x, y,
    digitech_logo,
    LOGO_WIDTH,
    LOGO_HEIGHT,
    BRAND_BLUE,
    BG_WHITE
  );
}

void drawCenteredText(
  const char *text,
  int baselineY,
  uint16_t color,
  uint8_t size = 1
) {
  tft.setFont(&FreeSansBold12pt7b);
  tft.setTextSize(size);
  tft.setTextColor(color, BG_WHITE);

  int16_t x1, y1;
  uint16_t w, h;

  tft.getTextBounds(text, 0, 0, &x1, &y1, &w, &h);

  int x = (320 - w) / 2;
  if (x < 2) x = 2;

  tft.setCursor(x, baselineY);
  tft.print(text);
}

void showManufacturerScreen() {
  tft.fillScreen(BG_WHITE);

  drawCenteredText("Manufactured by", 65, TIME_CHARCOAL);
  drawCenteredText("INFRA DIGITECH", 105, BRAND_BLUE);

  drawDigiTechLogo((320 - LOGO_WIDTH) / 2, 135);
}

void showTransmitterInitializing() {
  tft.fillScreen(BG_WHITE);

  drawCenteredText("SYSTEM", 92, TIME_CHARCOAL);
  drawCenteredText("  STARTING...", 128, BRAND_BLUE);

  drawDigiTechLogo((320 - LOGO_WIDTH) / 2, 158);
}

void showSystemFailure(const char *reason) {
  if (systemState == SYSTEM_FAILED &&
      strcmp(currentFailureReason, reason) == 0) {
    return;
  }

  strncpy(
    currentFailureReason,
    reason,
    sizeof(currentFailureReason) - 1
  );

  currentFailureReason[sizeof(currentFailureReason) - 1] = '\0';

  systemState = SYSTEM_FAILED;
  healthBoxDrawn = false;

  tft.fillScreen(BG_WHITE);

  drawCenteredText("SYSTEM FAULT", 62, WARN_CRIMSON);
  drawCenteredText(reason, 96, WARN_CRIMSON);
  drawCenteredText("Please contact", 132, TIME_CHARCOAL);
  drawCenteredText("service team", 162, TIME_CHARCOAL);

  drawDigiTechLogo((320 - LOGO_WIDTH) / 2, 188);
}

void drawStaticUI() {
  tft.fillScreen(BG_WHITE);

  tft.setFont(&FreeSansBold12pt7b);
  tft.setTextSize(1);

  drawDigiTechLogo(12, 8);

  tft.setTextColor(TIME_CHARCOAL, BG_WHITE);
  tft.setCursor(104, 34);
  tft.print("Master Clock");

  tft.drawFastHLine(12, 48, 296, LIGHT_GREY);

  drawCenteredText("INFRA DIGITECH", 229, BRAND_BLUE);

  currentDisplayedTime[0] = '\0';
  healthBoxDrawn = false;

  drawHealthStatusBox();
}

void drawHealthStatusBox() {
  if (systemState == SYSTEM_FAILED ||
      systemState == BOOT_SPLASH ||
      systemState == LORA_INITIALIZING) {
    return;
  }

  static bool lastDrawnGpsOK = false;
  static bool lastDrawnTxOK = false;

  if (healthBoxDrawn &&
      lastDrawnGpsOK == gpsOK &&
      lastDrawnTxOK == txOK) {
    return;
  }

  const int x = 62;
  const int y = 145;
  const int w = 196;
  const int h = 36;

  tft.fillRoundRect(x, y, w, h, 6, BG_WHITE);
  tft.drawRoundRect(x, y, w, h, 6, LIGHT_GREY);

  char statusText[22];

  if (gpsOK && txOK) {
    strcpy(statusText, "GPS OK | TX OK");
    drawCenteredText(statusText, 170, OK_GREEN);
  } else if (!gpsOK && txOK) {
    strcpy(statusText, "GPS -- | TX OK");
    drawCenteredText(statusText, 170, TIME_CHARCOAL);
  } else {
    strcpy(statusText, "GPS -- | TX --");
    drawCenteredText(statusText, 170, TIME_CHARCOAL);
  }

  healthBoxDrawn = true;
  lastDrawnGpsOK = gpsOK;
  lastDrawnTxOK = txOK;
}

void enterGpsAcquiringMode() {
  systemState = GPS_ACQUIRING;

  drawStaticUI();

  timeInitialized = false;
  clockTimerArmed = false;

  tft.fillRect(0, 86, 320, 52, BG_WHITE);
  drawCenteredText("GPS CONNECTING..", 120, WARN_CRIMSON);
}

void enterRunningMode() {
  systemState = RUNNING;

  // Clear only the clock area.
  // Do not redraw the entire screen during synchronization.
  tft.fillRect(0, 82, 320, 53, BG_WHITE);

  currentDisplayedTime[0] = '\0';

  formatAndDisplayTime();
}

void refreshHealthStatusBox() {
  if (systemState == RUNNING ||
      systemState == GPS_ACQUIRING) {
    drawHealthStatusBox();
  }
}

void formatAndDisplayTime() {
  char timeBuffer[9];

  snprintf(
    timeBuffer,
    sizeof(timeBuffer),
    "%02d:%02d:%02d",
    hh, mm, ss
  );

  updateTimeDisplay(timeBuffer);
}

void drawClockField(
  const char *field,
  int x,
  int baselineY,
  int clearW
) {
  tft.fillRect(
    x - 3,
    baselineY - 38,
    clearW + 6,
    47,
    BG_WHITE
  );

  tft.setFont(&FreeSansBold18pt7b);
  tft.setTextSize(1);
  tft.setTextColor(TIME_CHARCOAL, BG_WHITE);
  tft.setCursor(x, baselineY);
  tft.print(field);
}

void updateTimeDisplay(const char *newTime) {
  const int baselineY = 126;
  const int gap = 5;

  tft.setFont(&FreeSansBold18pt7b);
  tft.setTextSize(1);

  int16_t bx, by;
  uint16_t digitPairW, digitPairH, colonW, colonH;

  tft.getTextBounds(
    "00", 0, 0,
    &bx, &by,
    &digitPairW, &digitPairH
  );

  tft.getTextBounds(
    ":", 0, 0,
    &bx, &by,
    &colonW, &colonH
  );

  const int totalW =
    (digitPairW * 3) +
    (colonW * 2) +
    (gap * 4);

  const int startX = (320 - totalW) / 2;

  const int hourX = startX;
  const int colon1X = hourX + digitPairW + gap;
  const int minuteX = colon1X + colonW + gap;
  const int colon2X = minuteX + digitPairW + gap;
  const int secondX = colon2X + colonW + gap;

  bool firstDraw = (currentDisplayedTime[0] == '\0');

  tft.setTextColor(TIME_CHARCOAL, BG_WHITE);

  if (firstDraw) {
    tft.fillRect(0, 82, 320, 53, BG_WHITE);

    tft.setCursor(colon1X, baselineY);
    tft.print(":");

    tft.setCursor(colon2X, baselineY);
    tft.print(":");
  }

  char field[3];
  field[2] = '\0';

  // Hours
  if (firstDraw ||
      currentDisplayedTime[0] != newTime[0] ||
      currentDisplayedTime[1] != newTime[1]) {

    field[0] = newTime[0];
    field[1] = newTime[1];

    drawClockField(field, hourX, baselineY, digitPairW);
  }

  // Minutes
  if (firstDraw ||
      currentDisplayedTime[3] != newTime[3] ||
      currentDisplayedTime[4] != newTime[4]) {

    field[0] = newTime[3];
    field[1] = newTime[4];

    drawClockField(field, minuteX, baselineY, digitPairW);
  }

  // Seconds
  if (firstDraw ||
      currentDisplayedTime[6] != newTime[6] ||
      currentDisplayedTime[7] != newTime[7]) {

    field[0] = newTime[6];
    field[1] = newTime[7];

    drawClockField(field, secondX, baselineY, digitPairW);
  }

  strncpy(
    currentDisplayedTime,
    newTime,
    sizeof(currentDisplayedTime) - 1
  );

  currentDisplayedTime[8] = '\0';
}

// ---------------- GPS TIME / PSEUDO-PPS ----------------
void servicePseudoPps() {
  if (!ppsLocked) return;

  if ((unsigned long)(millis() - lastValidRmcMillis) > 5000UL) {
    ppsLocked = false;
    return;
  }

  // Signed subtraction safely handles micros() rollover.
  if ((int32_t)(micros() - nextTickMicros) >= 0) {
    ppsMicros = nextTickMicros;
    ppsCounter++;

    nextTickMicros += 1000000UL;
  }
}

void convertToIST(int &hours, int &minutes) {
  minutes += 30;
  hours += 5;

  if (minutes >= 60) {
    minutes -= 60;
    hours++;
  }

  if (hours >= 24) {
    hours -= 24;
  }
}

uint8_t loraReg(uint8_t addr) {
  SPI.beginTransaction(
    SPISettings(8000000, MSBFIRST, SPI_MODE0)
  );

  digitalWrite(LORA_SS, LOW);

  SPI.transfer(addr & 0x7F);
  uint8_t v = SPI.transfer(0x00);

  digitalWrite(LORA_SS, HIGH);

  SPI.endTransaction();

  return v;
}

bool loraAlive() {
  return
    loraReg(SX_REG_VERSION) == 0x12 &&
    loraReg(SX_REG_SYNCWORD) == loraSyncExpected;
}

bool configureLora() {
  LoRa.setPins(LORA_SS, LORA_RESET, LORA_DIO0);

  if (!LoRa.begin(LORA_FREQ)) {
    return false;
  }

  // These two lines must be AFTER LoRa.begin() (begin() resets the radio).
  LoRa.setSyncWord(LORA_SYNCWORD);
  LoRa.setTxPower(LORA_TX_POWER);
  LoRa.setSpreadingFactor(LORA_SF);
  LoRa.setSignalBandwidth(LORA_BW);
  LoRa.setCodingRate4(LORA_CR_DENOM);
  LoRa.setPreambleLength(8);

  LoRa.enableCrc();

  loraSyncExpected = loraReg(SX_REG_SYNCWORD);

  return true;
}

bool loraHealthy() {
  return loraInitialized && loraAlive();
}

void updateIntegratedHealth() {
  txOK = loraInitialized && loraAlive();

  gpsOK =
    gpsTimeAcquired &&
    !gpsFailed &&
    !gpsRecoveryPending &&
    ((unsigned long)(millis() - lastPpsMillis) <= PPS_FAIL_TIMEOUT_MS);

  refreshHealthStatusBox();
}

void markLoraFailed() {
  bool wasWorking = loraEverOk;

  loraInitialized = false;
  txOK = false;

  if (wasWorking) {
    loraFaultActive = true;

    timeInitialized = false;
    clockTimerArmed = false;

    showSystemFailure("LORA FAILED");
  }
}

void serviceLoraRecovery(bool forceNow) {
  if (loraInitialized) {
    if (!loraAlive()) {
      markLoraFailed();
      lastLoraRetry = 0;
    } else {
      return;
    }
  }

  unsigned long now = millis();

  if (!forceNow &&
      lastLoraRetry != 0 &&
      (unsigned long)(now - lastLoraRetry) < LORA_RETRY_INTERVAL_MS) {
    return;
  }

  lastLoraRetry = now;

  if (systemState == BOOT_SPLASH ||
      systemState == LORA_INITIALIZING) {
    systemState = LORA_INITIALIZING;
  }

  if (configureLora()) {
    loraInitialized = true;
    loraEverOk = true;
    txOK = true;
    loraFaultActive = false;

    if (gpsTimeAcquired &&
        !gpsFailed &&
        !gpsRecoveryPending) {
      gpsOK = true;
    }

    if (systemState == SYSTEM_FAILED &&
        strcmp(currentFailureReason, "LORA FAILED") == 0) {

      currentFailureReason[0] = '\0';
      enterGpsAcquiringMode();

    } else if (systemState == LORA_INITIALIZING) {
      enterGpsAcquiringMode();

    } else {
      refreshHealthStatusBox();
    }

  } else {
    txOK = false;

    if (loraEverOk) {
      loraFaultActive = true;
      showSystemFailure("LORA FAILED");
    }
  }
}

void reportHealth(bool forceReport) {
  unsigned long now = millis();

  if (!forceReport &&
      (unsigned long)(now - lastHealthReport) < HEALTH_REPORT_INTERVAL_MS) {
    return;
  }

  lastHealthReport = now;

  serviceLoraRecovery(false);
  updateIntegratedHealth();
}

// ---------------- PPS HANDLER ----------------
void handleNewPps() {
  unsigned long snapshot;

  noInterrupts();
  snapshot = ppsCounter;
  interrupts();

  if (snapshot == handledPpsCounter) {
    return;
  }

  handledPpsCounter = snapshot;

  lastPpsMillis = millis();
  lastPpsReceived = lastPpsMillis;

  if (firstTransmitDone &&
      !gpsFailed &&
      !loraFaultActive &&
      gpsBaseValid) {

    // Time of THIS tick = GPS base time + number of ticks since the base.
    long delta = (long)(snapshot - gpsBaseTick);
    long total = (gpsBaseSecOfDay + delta) % 86400L;

    if (total < 0) {
      total += 86400L;
    }

    hh = (int)(total / 3600L);
    mm = (int)((total % 3600L) / 60L);
    ss = (int)(total % 60L);

    timeInitialized = true;
    clockTimerArmed = true;
    clockTickAnchorMs = lastPpsMillis;

    if (systemState != RUNNING) {
      enterRunningMode();
    } else {
      formatAndDisplayTime();
    }
  }

  updateIntegratedHealth();
}

// ---------------- NMEA PROCESSING ----------------
bool processNmea(char *s) {
  if (s[0] != '$') {
    return false;
  }

  char *star = strchr(s, '*');

  if (!star || star[1] == 0 || star[2] == 0) {
    return false;
  }

  uint8_t cs = 0;

  for (char *p = s + 1; p < star; p++) {
    cs ^= (uint8_t)*p;
  }

  char hex[3] = {
    star[1],
    star[2],
    0
  };

  if (cs != (uint8_t)strtoul(hex, NULL, 16)) {
    return false;
  }

  lastNmeaMillis = millis();

  *star = 0;

  if (strlen(s) < 6 ||
      strncmp(s + 3, "RMC", 3) != 0) {
    return false;
  }

  char *f[12];
  uint8_t n = 0;

  char *p = s;
  f[n++] = p;

  while (*p && n < 12) {
    if (*p == ',') {
      *p = 0;
      f[n++] = p + 1;
    }

    p++;
  }

  if (n < 10 ||
      f[2][0] != 'A' ||
      strlen(f[1]) < 6 ||
      strlen(f[9]) < 6) {
    return false;
  }

  int yy =
    (f[9][4] - '0') * 10 +
    (f[9][5] - '0');

  if (yy <= 25) {
    return false;
  }

  int h =
    (f[1][0] - '0') * 10 +
    (f[1][1] - '0');

  int m =
    (f[1][2] - '0') * 10 +
    (f[1][3] - '0');

  int sc =
    (f[1][4] - '0') * 10 +
    (f[1][5] - '0');

  if (h > 23 || m > 59 || sc > 59) {
    return false;
  }

  // IMPORTANT:
  // Update only GPS time here.
  // Do not overwrite displayed hh/mm/ss.
  convertToIST(h, m);

  gpsHh = h;
  gpsMm = m;
  gpsSs = sc;
  gpsClockValid = true;

  lastValidRmcMillis = millis();

  // This RMC belongs to the tick that happened just BEFORE its burst began.
  rmcPpsCount = ticksAtBurstStart;

  gpsBaseSecOfDay = (long)h * 3600L + (long)m * 60L + (long)sc;
  gpsBaseTick = ticksAtBurstStart;
  gpsBaseValid = true;

  unsigned long target =
    burstStartMicros -
    (NMEA_START_DELAY_MS * 1000UL) +
    1000000UL;

  if (!ppsLocked) {
    nextTickMicros = target;
    ppsLocked = true;

  } else {
    // Correct phase gradually using signed time difference.
    int32_t phaseError =
      (int32_t)(target - nextTickMicros);

    nextTickMicros += phaseError / 4;
  }

  return true;
}

bool gpsDrain() {
  bool got = false;

  while (GPS_PORT.available()) {
    char c = (char)GPS_PORT.read();

    unsigned long nowU = micros();

    if (lastByteMicros == 0 ||
        (unsigned long)(nowU - lastByteMicros) > 200000UL) {
      burstStartMicros = nowU;

      // Make sure the tick for this GPS second is already counted,
      // then remember the tick count at the start of the burst.
      servicePseudoPps();
      ticksAtBurstStart = ppsCounter;
    }

    lastByteMicros = nowU;

    if (c == '$') {
      nmeaLen = 0;
      nmeaOverflow = false;
    }

    if (c == '\n' || c == '\r') {
      if (nmeaLen > 6 && !nmeaOverflow) {
        nmea[nmeaLen] = 0;

        if (processNmea(nmea)) {
          got = true;
        }
      }

      nmeaLen = 0;
      nmeaOverflow = false;

    } else if (nmeaLen < sizeof(nmea) - 1) {
      nmea[nmeaLen++] = c;

    } else {
      nmeaOverflow = true;
    }
  }

  return got;
}

bool gpsTimeFreshForNextPps() {
  if (!gpsClockValid ||
      lastValidRmcMillis == 0 ||
      (unsigned long)(millis() - lastValidRmcMillis) > 1500UL) {
    return false;
  }

  unsigned long c;

  noInterrupts();
  c = ppsCounter;
  interrupts();

  return c == rmcPpsCount;
}

bool initializeGpsHardware() {
  gpsDrain();

  return
    lastNmeaMillis != 0 &&
    (unsigned long)(millis() - lastNmeaMillis) < 2000UL;
}

bool gpsHasValidTime() {
  gpsDrain();

  return gpsTimeFreshForNextPps();
}

// ---------------- GPS RECOVERY ----------------
// Display now follows GPS directly, so no staged time is needed.
void sendRecoverySyncForNextPps() {
  if (!gpsClockValid) {
    return;
  }

  firstTransmitDone = true;
}

// ---------------- LORA TRANSMISSION ----------------
bool sendScheduledPacket() {
  if (!loraHealthy()) {
    markLoraFailed();
    serviceLoraRecovery(true);
    return false;
  }

  if (!LoRa.beginPacket()) {
    markLoraFailed();
    serviceLoraRecovery(true);
    return false;
  }

  LoRa.write((uint8_t *)preparedMessage, 6);
  LoRa.write((uint8_t)'\r');
  LoRa.write((uint8_t)'\n');

  unsigned long startCount;

  noInterrupts();
  startCount = ppsCounter;
  interrupts();

  unsigned long waitStart = millis();

  // Wait for the next software PPS.
  while (true) {
    servicePseudoPps();
    gpsDrain();

    unsigned long nowCount;

    noInterrupts();
    nowCount = ppsCounter;
    interrupts();

    if (nowCount != startCount) {
      break;
    }

    if ((unsigned long)(millis() - waitStart) > PPS_FAIL_TIMEOUT_MS) {
      gpsFailed = true;
      gpsTimeAcquired = false;

      recoveringGps = true;
      gpsRecoveryPending = true;

      lastGpsRetry = 0;
      gpsOK = false;
      timeInitialized = false;

      showSystemFailure("GPS FAILED");

      return false;
    }
  }

  unsigned long ppsAt;

  noInterrupts();
  ppsAt = ppsMicros;
  interrupts();

  lastPpsMillis = millis();
  lastPpsReceived = lastPpsMillis;

  // Update the display for second :59 right now (does not delay the
  // transmit, because the transmit point is measured from ppsAt).
  handleNewPps();

  // Wait until the configured transmit point.
  while ((unsigned long)(micros() - ppsAt) < WAIT_TIME_MICROS) {
    gpsDrain();
  }

  LoRa.endPacket();

  firstTransmitDone = true;

  updateIntegratedHealth();

  return true;
}

// ---------------- SETUP ----------------
void setup() {
  Serial.begin(115200);

  GPS_PORT.begin(GPS_BAUD);

  delay(300);

  pinMode(LORA_SS, OUTPUT);
  digitalWrite(LORA_SS, HIGH);

  SPI.begin();

  LoRa.setPins(
    LORA_SS,
    LORA_RESET,
    LORA_DIO0
  );

  SPI_TFT.begin();

  tft.begin();
  tft.setRotation(1);
  tft.fillScreen(BG_WHITE);

  showManufacturerScreen();

  unsigned long splashStart = millis();

  while ((unsigned long)(millis() - splashStart) < 2000UL) {
    gpsDrain();
  }

  systemState = LORA_INITIALIZING;
  loraInitStarted = millis();

  showTransmitterInitializing();

  serviceLoraRecovery(true);

  unsigned long gpsWaitStart = millis();

  while ((unsigned long)(millis() - gpsWaitStart) < 2000UL &&
         lastNmeaMillis == 0) {
    gpsDrain();
  }

  if (!initializeGpsHardware()) {
    gpsFailed = true;

    recoveringGps = true;
    gpsRecoveryPending = true;

    lastGpsRetry = millis();
    gpsOK = false;

    showSystemFailure("GPS FAILED");

  } else {
    gpsFailed = false;
    gpsRecoveryPending = false;

    gpsAcquireStarted = millis();

    if (loraInitialized) {
      enterGpsAcquiringMode();
    }
  }

  gpsAcquireStarted = millis();
  lastHealthReport = millis();

  Serial.println(
    F("STM32 GPS MASTER + LORA TX + TFT READY")
  );
}

// ---------------- MAIN LOOP ----------------
void loop() {
  servicePseudoPps();
  handleNewPps();

  serviceLoraRecovery(false);

  if (systemState == LORA_INITIALIZING &&
      !loraInitialized &&
      (unsigned long)(millis() - loraInitStarted) > 10000UL) {

    static bool reconnectScreenShown = false;

    if (!reconnectScreenShown) {
      tft.fillScreen(BG_WHITE);

      drawCenteredText("TX / LORA FAILED", 82, WARN_CRIMSON);
      drawCenteredText("Reconnecting...", 120, TIME_CHARCOAL);

      drawDigiTechLogo(
        (320 - LOGO_WIDTH) / 2,
        158
      );

      reconnectScreenShown = true;
    }
  }

  if (loraInitialized &&
      systemState == LORA_INITIALIZING) {
    enterGpsAcquiringMode();
  }

  // -------- GPS HARDWARE RECONNECT / RECOVERY --------
  if (gpsFailed) {
    unsigned long now = millis();

    gpsDrain();

    if (lastGpsRetry == 0 ||
        (unsigned long)(now - lastGpsRetry) >= GPS_RETRY_INTERVAL_MS) {

      lastGpsRetry = now;

      if (initializeGpsHardware()) {
        gpsFailed = false;
        gpsTimeAcquired = false;
        gpsRecoveryPending = true;

        timeInitialized = false;
        gpsBaseValid = false;

        gpsAcquireStarted = now;

        enterGpsAcquiringMode();
      }
    }

    reportHealth(false);
    return;
  }

  // -------- INITIAL GPS ACQUISITION / RECOVERY --------
  if (!gpsTimeAcquired) {
    bool validTimeNow = gpsHasValidTime();

    bool recentPps =
      (lastPpsMillis != 0 &&
       (unsigned long)(millis() - lastPpsMillis) <= PPS_FAIL_TIMEOUT_MS);

    if (validTimeNow && recentPps) {
      gpsTimeAcquired = true;
      gpsFailed = false;
      gpsRecoveryPending = false;

      gpsOK = true;

      if (!firstTransmitDone || recoveringGps) {
        sendRecoverySyncForNextPps();
      }

      recoveringGps = false;

      updateIntegratedHealth();

    } else if ((unsigned long)(millis() - gpsAcquireStarted) >=
               GPS_ACQUIRE_TIMEOUT_MS) {

      gpsFailed = true;
      recoveringGps = true;
      gpsRecoveryPending = true;

      lastGpsRetry = 0;
      gpsOK = false;

      showSystemFailure("GPS FAILED");

      reportHealth(true);
      return;
    }

    reportHealth(false);
    return;
  }

  // -------- NORMAL GPS MONITORING --------
  bool newRmc = gpsDrain();

  if ((unsigned long)(millis() - lastPpsMillis) > PPS_FAIL_TIMEOUT_MS ||
      (unsigned long)(millis() - lastNmeaMillis) > PPS_FAIL_TIMEOUT_MS) {

    gpsFailed = true;
    gpsTimeAcquired = false;

    recoveringGps = true;
    gpsRecoveryPending = true;

    lastGpsRetry = 0;
    gpsOK = false;
    timeInitialized = false;

    showSystemFailure("GPS FAILED");

    reportHealth(true);
    return;
  }

  // -------- SCHEDULED LORA TRANSMISSION --------
  // Use GPS time for scheduling, not the displayed clock.
  if (newRmc &&
      gpsTimeFreshForNextPps() &&
      gpsSs == GPS_TRIGGER_SEC) {

    int target_mm = gpsMm + 1;
    int target_hh = gpsHh;

    if (target_mm >= 60) {
      target_mm = 0;
      target_hh++;

      if (target_hh >= 24) {
        target_hh = 0;
      }
    }

    int targetMinuteOfDay =
      target_hh * 60 + target_mm;

    if ((target_mm % TRANSMIT_INTERVAL_MINUTES) == 0 &&
        targetMinuteOfDay != lastTransmitMinuteOfDay) {

      snprintf(
        preparedMessage,
        sizeof(preparedMessage),
        "%02d%02d00",
        target_hh,
        target_mm
      );

      if (sendScheduledPacket()) {
        lastTransmitMinuteOfDay = targetMinuteOfDay;
      }
    }
  }

  // -------- GPS FAILURE GRACE PERIOD --------
  if (gpsFailurePending &&
      (unsigned long)(millis() - gpsFailurePendingSince) >= GPS_FAILURE_GRACE_MS) {

    gpsFailurePending = false;
    gpsFaultActive = true;

    showSystemFailure("GPS FAILED");
  }

  reportHealth(false);
}

// ---------------- CLOCK INCREMENT ----------------
void incrementOneSecond() {
  ss++;

  if (ss >= 60) {
    ss = 0;
    mm++;

    if (mm >= 60) {
      mm = 0;
      hh++;

      if (hh >= 24) {
        hh = 0;
      }
    }
  }
}
