#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <string.h>
#include <stdio.h>

#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>

// =====================================================
// STM32F103C8T6 - ILI9341 CONNECTIONS
// =====================================================

// SPI1 hardware pins:
// PA5 = SCK
// PA6 = MISO
// PA7 = MOSI

#define TFT_CS    PA4
#define TFT_DC    PB1
#define TFT_RST   PB0

Adafruit_ILI9341 tft(&SPI, TFT_DC, TFT_CS, TFT_RST);

// =====================================================
// COLORS
// =====================================================

#define BG_WHITE      0xFFFF
#define TIME_CHARCOAL 0x3186
#define BRAND_BLUE    0x0193
#define WARN_CRIMSON  0xC800
#define OK_GREEN      0x05E0
#define LIGHT_GREY    0xDEFB

#define LOGO_WIDTH  80
#define LOGO_HEIGHT 29

// =====================================================
// INFRA DIGITECH LOGO
// =====================================================

const unsigned char digitech_logo[] PROGMEM = {
  0x00,0x00,0x00,0x0F,0xFF,0xFF,0xF0,0x00,0x00,0x00,
  0x00,0x00,0x03,0xFF,0xFF,0xFF,0xFF,0xC0,0x00,0x00,
  0x00,0x00,0x7F,0xFF,0xFF,0xFF,0xFF,0xFE,0x00,0x00,
  0x00,0x07,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xE0,0x00,
  0x00,0x1F,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xF8,0x00,
  0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0x00,
  0x03,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xC0,
  0x07,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xE0,
  0x1F,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xF8,
  0x3F,0xC3,0xFF,0xFF,0xFF,0x80,0x7F,0xFF,0xFF,0xFC,
  0x7F,0xC6,0xFF,0xFF,0xFF,0xB3,0x7F,0xFF,0xFF,0xFE,
  0x7F,0xE6,0x7F,0xFF,0xFF,0xB3,0x7F,0xFF,0xFF,0xFE,
  0xFF,0xE7,0x73,0xA6,0x3F,0xB3,0x66,0x6D,0x33,0xFF,
  0xFF,0xE7,0x37,0x77,0x7F,0xF3,0xE7,0x4D,0xBB,0xFF,
  0xFF,0xE7,0x37,0x7F,0x7F,0xF3,0xE7,0xDF,0xB3,0xFF,
  0xFF,0xE7,0x77,0x7F,0x70,0xF3,0xE1,0xDF,0x93,0xFF,
  0xFF,0xE7,0x77,0x67,0x7F,0xF3,0xE7,0xDF,0xBB,0xFF,
  0x7F,0xEE,0x77,0x77,0x7F,0xF3,0xE7,0x5D,0xBB,0xFE,
  0x7F,0xC6,0xF3,0x67,0x7F,0xF3,0xE7,0x4D,0x33,0xFE,
  0x3F,0xFB,0xFF,0x9F,0xFF,0xED,0xFE,0xE3,0xFF,0xFC,
  0x1F,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xF8,
  0x07,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xE0,
  0x03,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xC0,
  0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0x00,
  0x00,0x1F,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xF8,0x00,
  0x00,0x07,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xE0,0x00,
  0x00,0x00,0x7F,0xFF,0xFF,0xFF,0xFF,0xFE,0x00,0x00,
  0x00,0x00,0x03,0xFF,0xFF,0xFF,0xFF,0xC0,0x00,0x00,
  0x00,0x00,0x00,0x0F,0xFF,0xFF,0xF0,0x00,0x00,0x00
};

// =====================================================
// SYSTEM STATES
// =====================================================

enum SystemState {
  BOOT_SPLASH,
  LORA_INITIALIZING,
  GPS_ACQUIRING,
  RUNNING,
  SYSTEM_FAILED
};

SystemState systemState = BOOT_SPLASH;

int hh = 0;
int mm = 0;
int ss = 0;

bool timeInitialized = false;

bool pendingSync = false;
int pendingHh = 0;
int pendingMm = 0;
int pendingSs = 0;

bool gpsOK = false;
bool txOK = false;
bool loraStatusReceived = false;
bool loraFaultActive = false;
bool loraEverOk = false;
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

char serialLine[40];
uint8_t serialLineIndex = 0;

// =====================================================
// FUNCTION DECLARATIONS
// =====================================================

void formatAndDisplayTime();
void updateTimeDisplay(const char *newTime);
void readSerialInput();
void processSerialLine(const char *line);
void enterRunningMode();
void enterGpsAcquiringMode();
void showSystemFailure(const char *reason);
void drawHealthStatusBox();
void refreshHealthStatusBox();
void handlePps();
void serviceLocalClock();

// =====================================================
// LOGO DRAWING
// =====================================================

void drawDigiTechLogo(int x, int y) {

  tft.fillRect(
    x, y,
    LOGO_WIDTH,
    LOGO_HEIGHT,
    BG_WHITE
  );

  tft.drawBitmap(
    x, y,
    digitech_logo,
    LOGO_WIDTH,
    LOGO_HEIGHT,
    BRAND_BLUE
  );
}

// =====================================================
// TEXT DRAWING
// =====================================================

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

  tft.getTextBounds(
    text, 0, 0,
    &x1, &y1, &w, &h
  );

  int x = (320 - w) / 2;

  if (x < 2) x = 2;

  tft.setCursor(x, baselineY);
  tft.print(text);
}

// =====================================================
// MANUFACTURER SCREEN
// =====================================================

void showManufacturerScreen() {

  tft.fillScreen(BG_WHITE);

  drawCenteredText(
    "Manufactured by",
    65,
    TIME_CHARCOAL
  );

  drawCenteredText(
    "INFRA DIGITECH",
    105,
    BRAND_BLUE
  );

  drawDigiTechLogo(
    (320 - LOGO_WIDTH) / 2,
    135
  );
}

// =====================================================
// TRANSMITTER INITIALIZATION SCREEN
// =====================================================

void showTransmitterInitializing() {

  tft.fillScreen(BG_WHITE);

  drawCenteredText(
    "SYSTEM",
    92,
    TIME_CHARCOAL
  );

  drawCenteredText(
    "STARTING...",
    128,
    BRAND_BLUE
  );

  drawDigiTechLogo(
    (320 - LOGO_WIDTH) / 2,
    158
  );
}

// =====================================================
// SYSTEM FAILURE SCREEN
// =====================================================

void showSystemFailure(const char *reason) {

  if (
    systemState == SYSTEM_FAILED &&
    strcmp(currentFailureReason, reason) == 0
  ) {
    return;
  }

  strncpy(
    currentFailureReason,
    reason,
    sizeof(currentFailureReason) - 1
  );

  currentFailureReason[
    sizeof(currentFailureReason) - 1
  ] = '\0';

  systemState = SYSTEM_FAILED;
  healthBoxDrawn = false;

  tft.fillScreen(BG_WHITE);

  drawCenteredText(
    "SYSTEM FAULT",
    62,
    WARN_CRIMSON
  );

  drawCenteredText(
    reason,
    96,
    WARN_CRIMSON
  );

  drawCenteredText(
    "Please contact",
    132,
    TIME_CHARCOAL
  );

  drawCenteredText(
    "service team",
    162,
    TIME_CHARCOAL
  );

  drawDigiTechLogo(
    (320 - LOGO_WIDTH) / 2,
    188
  );
}

// =====================================================
// HEALTH STATUS BOX
// =====================================================

void drawHealthStatusBox() {

  if (
    systemState == SYSTEM_FAILED ||
    systemState == BOOT_SPLASH ||
    systemState == LORA_INITIALIZING
  ) {
    return;
  }

  const int x = 62;
  const int y = 145;
  const int w = 196;
  const int h = 36;

  tft.fillRoundRect(
    x, y, w, h, 6, BG_WHITE
  );

  tft.drawRoundRect(
    x, y, w, h, 6, LIGHT_GREY
  );

  char statusText[22];

  if (gpsOK && txOK) {

    strcpy(statusText, "GPS OK | TX OK");

    drawCenteredText(
      statusText, 170, OK_GREEN
    );

  } else if (!gpsOK && txOK) {

    strcpy(statusText, "GPS -- | TX OK");

    drawCenteredText(
      statusText, 170, TIME_CHARCOAL
    );

  } else {

    strcpy(statusText, "GPS -- | TX --");

    drawCenteredText(
      statusText, 170, TIME_CHARCOAL
    );
  }

  healthBoxDrawn = true;
}

// =====================================================
// MAIN STATIC UI
// =====================================================

void drawStaticUI() {

  tft.fillScreen(BG_WHITE);

  tft.setFont(&FreeSansBold12pt7b);
  tft.setTextSize(1);

  drawDigiTechLogo(12, 8);

  tft.setTextColor(
    TIME_CHARCOAL,
    BG_WHITE
  );

  tft.setCursor(104, 34);
  tft.print("Master Clock");

  tft.drawFastHLine(
    12, 48, 296, LIGHT_GREY
  );

  drawCenteredText(
    "INFRA DIGITECH",
    229,
    BRAND_BLUE
  );

  currentDisplayedTime[0] = '\0';

  healthBoxDrawn = false;

  drawHealthStatusBox();
}

// =====================================================
// GPS ACQUIRING MODE
// =====================================================

void enterGpsAcquiringMode() {

  systemState = GPS_ACQUIRING;

  drawStaticUI();

  timeInitialized = false;
  clockTimerArmed = false;
  pendingSync = false;

  tft.fillRect(
    0, 86, 320, 52, BG_WHITE
  );

  drawCenteredText(
    "GPS CONNECTING..",
    120,
    WARN_CRIMSON
  );
}

// =====================================================
// RUNNING MODE
// =====================================================

void enterRunningMode() {

  systemState = RUNNING;

  drawStaticUI();

  formatAndDisplayTime();
}

// =====================================================
// HEALTH STATUS REFRESH
// =====================================================

void refreshHealthStatusBox() {

  if (
    systemState == RUNNING ||
    systemState == GPS_ACQUIRING
  ) {
    drawHealthStatusBox();
  }
}

// =====================================================
// TIME VALIDATION
// =====================================================

bool parseSixDigitTime(
  const char *timeText,
  int &outH,
  int &outM,
  int &outS
) {

  if (strlen(timeText) != 6) return false;

  for (uint8_t i = 0; i < 6; i++) {

    if (
      timeText[i] < '0' ||
      timeText[i] > '9'
    ) {
      return false;
    }
  }

  outH =
    (timeText[0] - '0') * 10 +
    (timeText[1] - '0');

  outM =
    (timeText[2] - '0') * 10 +
    (timeText[3] - '0');

  outS =
    (timeText[4] - '0') * 10 +
    (timeText[5] - '0');

  return (
    outH <= 23 &&
    outM <= 59 &&
    outS <= 59
  );
}

// =====================================================
// STAGE RECEIVED TIME
// =====================================================

void stageReceivedTime(const char *timeText) {

  int h, m, s;

  if (!parseSixDigitTime(timeText, h, m, s)) {
    return;
  }

  pendingHh = h;
  pendingMm = m;
  pendingSs = s;

  pendingSync = true;
}

// =====================================================
// CLOCK INCREMENT
// =====================================================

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

// =====================================================
// PPS HANDLING
// =====================================================

void handlePps() {

  unsigned long now = millis();

  lastPpsReceived = now;

  if (pendingSync) {

    hh = pendingHh;
    mm = pendingMm;
    ss = pendingSs;

    pendingSync = false;

    timeInitialized = true;

    clockTickAnchorMs = now;
    clockTimerArmed = true;

    if (systemState != RUNNING) {

      enterRunningMode();

    } else {

      formatAndDisplayTime();
    }

    return;
  }

  if (
    !timeInitialized ||
    systemState != RUNNING ||
    !clockTimerArmed
  ) {
    return;
  }

  unsigned long sinceAnchor =
    (unsigned long)(now - clockTickAnchorMs);

  unsigned long phase =
    sinceAnchor % CLOCK_TICK_MS;

  unsigned long distanceToBoundary = phase;

  if (phase > (CLOCK_TICK_MS / 2UL)) {

    distanceToBoundary =
      CLOCK_TICK_MS - phase;
  }

  if (
    distanceToBoundary >
    PPS_PHASE_CORRECTION_THRESHOLD_MS
  ) {

    long phaseError =
      (phase <= (CLOCK_TICK_MS / 2UL))
      ? (long)phase
      : (long)phase - (long)CLOCK_TICK_MS;

    const long MAX_PHASE_NUDGE_MS = 8L;

    if (phaseError > MAX_PHASE_NUDGE_MS) {
      phaseError = MAX_PHASE_NUDGE_MS;
    }

    if (phaseError < -MAX_PHASE_NUDGE_MS) {
      phaseError = -MAX_PHASE_NUDGE_MS;
    }

    clockTickAnchorMs =
      (unsigned long)(
        (long)clockTickAnchorMs + phaseError
      );
  }
}

// =====================================================
// LOCAL CLOCK SERVICE
// =====================================================

void serviceLocalClock() {

  if (
    !timeInitialized ||
    systemState != RUNNING ||
    !clockTimerArmed
  ) {
    return;
  }

  unsigned long now = millis();

  unsigned long elapsed =
    (unsigned long)(now - clockTickAnchorMs);

  if (elapsed < CLOCK_TICK_MS) return;

  unsigned long ticks =
    elapsed / CLOCK_TICK_MS;

  clockTickAnchorMs +=
    ticks * CLOCK_TICK_MS;

  while (ticks--) {
    incrementOneSecond();
  }

  formatAndDisplayTime();
}

// =====================================================
// SERIAL MESSAGE PROCESSING
// =====================================================

void processSerialLine(const char *line) {

  if (strcmp(line, "LORA_INIT") == 0) {
    return;
  }

  // ---------------- LORA OK ----------------

  if (strcmp(line, "LORA_OK") == 0) {

    loraStatusReceived = true;

    txOK = true;
    loraEverOk = true;

    if (loraFaultActive) {

      loraFaultActive = false;

      if (gpsFaultActive) {

        showSystemFailure("GPS FAILED");

      } else if (timeInitialized) {

        enterRunningMode();

      } else {

        enterGpsAcquiringMode();
      }

    } else {

      refreshHealthStatusBox();

      if (systemState == LORA_INITIALIZING) {

        if (gpsFaultActive) {

          showSystemFailure("GPS FAILED");

        } else {

          enterGpsAcquiringMode();
        }
      }
    }

    return;
  }

  // ---------------- LORA FAIL ----------------

  if (strcmp(line, "LORA_FAIL") == 0) {

    loraStatusReceived = true;

    txOK = false;

    if (!loraEverOk) {

      loraFaultActive = false;

      return;
    }

    loraFaultActive = true;

    timeInitialized = false;
    clockTimerArmed = false;
    pendingSync = false;

    showSystemFailure("LORA FAILED");

    return;
  }

  // ---------------- GPS SEARCHING ----------------

  if (strcmp(line, "GPS_SEARCHING") == 0) {

    if (loraFaultActive) return;

    gpsOK = false;

    gpsFaultActive = false;
    gpsFailurePending = false;

    refreshHealthStatusBox();

    if (
      systemState == LORA_INITIALIZING &&
      txOK
    ) {
      enterGpsAcquiringMode();
    }

    return;
  }

  // ---------------- GPS OK ----------------

  if (strcmp(line, "GPS_OK") == 0) {

    gpsOK = true;

    gpsFaultActive = false;
    gpsFailurePending = false;

    if (
      systemState == SYSTEM_FAILED &&
      !loraFaultActive
    ) {

      enterGpsAcquiringMode();

    } else if (!loraFaultActive) {

      refreshHealthStatusBox();
    }

    return;
  }

  // ---------------- GPS FAIL ----------------

  if (strcmp(line, "GPS_FAIL") == 0) {

    gpsOK = false;

    if (
      timeInitialized ||
      systemState == RUNNING
    ) {

      gpsFailurePending = false;
      gpsFaultActive = true;

      timeInitialized = false;
      clockTimerArmed = false;
      pendingSync = false;

      if (!loraFaultActive && loraEverOk) {
        showSystemFailure("GPS FAILED");
      }

    } else if (!gpsFailurePending) {

      gpsFailurePending = true;
      gpsFailurePendingSince = millis();
    }

    return;
  }

  // ---------------- PPS ----------------

  if (strcmp(line, "PPS") == 0) {

    handlePps();

    return;
  }

  // ---------------- SYNC ----------------

  if (strncmp(line, "SYNC:", 5) == 0) {

    if (
      !timeInitialized ||
      systemState != RUNNING
    ) {
      stageReceivedTime(line + 5);
    }

    return;
  }

  // ---------------- HEALTH ----------------

  if (
    strcmp(
      line,
      "HEALTH:GPS_OK,TX_OK"
    ) == 0
  ) {

    gpsOK = true;
    gpsFaultActive = false;
    gpsFailurePending = false;

    txOK = true;

    loraEverOk = true;
    loraFaultActive = false;

    if (systemState == SYSTEM_FAILED) {

      enterGpsAcquiringMode();

    } else {

      refreshHealthStatusBox();
    }

    return;
  }

  // ---------------- OLD FORMAT ----------------

  if (strlen(line) == 6) {

    stageReceivedTime(line);
  }
}

// =====================================================
// SERIAL INPUT READING
// USART1: PA10 = RX, PA9 = TX
// =====================================================

void readSerialInput() {

  while (Serial1.available() > 0) {

    char c = Serial1.read();

    if (c == '\r') continue;

    if (c == '\n') {

      serialLine[serialLineIndex] = '\0';

      if (serialLineIndex > 0) {
        processSerialLine(serialLine);
      }

      serialLineIndex = 0;

    } else if (
      serialLineIndex < sizeof(serialLine) - 1
    ) {

      serialLine[serialLineIndex++] = c;

    } else {

      serialLineIndex = 0;
    }
  }
}

// =====================================================
// SETUP
// =====================================================

void setup() {

  // USART1 communication
  Serial1.begin(9600);

  // Initialize STM32 hardware SPI1
  SPI.begin();

  delay(100);

  // Initialize ILI9341 TFT
  tft.begin(1000000);

  // Landscape: 320 x 240
  tft.setRotation(1);

  tft.fillScreen(BG_WHITE);

  showManufacturerScreen();

  unsigned long splashStart = millis();

  while (
    (unsigned long)(millis() - splashStart) < 2000UL
  ) {

    readSerialInput();
  }

  if (systemState == SYSTEM_FAILED) {
    return;
  }

  systemState = LORA_INITIALIZING;

  loraInitStarted = millis();

  if (loraFaultActive) {

    tft.fillScreen(BG_WHITE);

    drawCenteredText(
      "TX / LORA FAILED",
      82,
      WARN_CRIMSON
    );

    drawCenteredText(
      "Reconnecting...",
      120,
      TIME_CHARCOAL
    );

    drawDigiTechLogo(
      (320 - LOGO_WIDTH) / 2,
      158
    );

  } else {

    showTransmitterInitializing();
  }

  unsigned long initScreenStart = millis();

  while (
    (unsigned long)(millis() - initScreenStart) < 600UL
  ) {

    readSerialInput();

    if (systemState == SYSTEM_FAILED) {
      return;
    }
  }

  if (
    loraStatusReceived &&
    txOK &&
    systemState == LORA_INITIALIZING
  ) {

    if (gpsFaultActive) {

      showSystemFailure("GPS FAILED");

    } else {

      enterGpsAcquiringMode();
    }
  }
}

// =====================================================
// MAIN LOOP
// =====================================================

void loop() {

  readSerialInput();

  serviceLocalClock();

  // GPS failure grace period

  if (
    gpsFailurePending &&
    !loraFaultActive &&
    (unsigned long)(
      millis() - gpsFailurePendingSince
    ) >= GPS_FAILURE_GRACE_MS
  ) {

    gpsFailurePending = false;

    gpsFaultActive = true;

    timeInitialized = false;
    clockTimerArmed = false;
    pendingSync = false;

    if (loraEverOk) {

      showSystemFailure("GPS FAILED");
    }
  }

  if (systemState == SYSTEM_FAILED) {
    return;
  }

  // LORA INITIALIZATION TIMEOUT

  if (systemState == LORA_INITIALIZING) {

    if (
      !loraFaultActive &&
      (unsigned long)(
        millis() - loraInitStarted
      ) > 10000UL
    ) {

      loraFaultActive = true;

      txOK = false;

      tft.fillScreen(BG_WHITE);

      drawCenteredText(
        "TX / LORA FAILED",
        82,
        WARN_CRIMSON
      );

      drawCenteredText(
        "Reconnecting...",
        120,
        TIME_CHARCOAL
      );

      drawDigiTechLogo(
        (320 - LOGO_WIDTH) / 2,
        158
      );
    }

    return;
  }

  // PPS WATCHDOG

  if (
    timeInitialized &&
    (unsigned long)(
      millis() - lastPpsReceived
    ) > PPS_DISPLAY_FAIL_TIMEOUT_MS
  ) {

    gpsOK = false;

    gpsFaultActive = true;
    gpsFailurePending = false;

    timeInitialized = false;
    clockTimerArmed = false;
    pendingSync = false;

    showSystemFailure("GPS FAILED");

    return;
  }

  if (
    systemState == GPS_ACQUIRING &&
    !timeInitialized
  ) {

    if (!healthBoxDrawn) {

      drawHealthStatusBox();
    }
  }
}

// =====================================================
// FORMAT CLOCK TIME
// =====================================================

void formatAndDisplayTime() {

  char timeBuffer[9];

  snprintf(
    timeBuffer,
    sizeof(timeBuffer),
    "%02d:%02d:%02d",
    hh,
    mm,
    ss
  );

  updateTimeDisplay(timeBuffer);
}

// =====================================================
// DRAW INDIVIDUAL CLOCK FIELD
// =====================================================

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

  tft.setTextColor(
    TIME_CHARCOAL,
    BG_WHITE
  );

  tft.setCursor(x, baselineY);

  tft.print(field);
}

// =====================================================
// UPDATE CLOCK DISPLAY
// =====================================================

void updateTimeDisplay(const char *newTime) {

  const int baselineY = 126;
  const int gap = 5;

  tft.setFont(&FreeSansBold18pt7b);

  tft.setTextSize(1);

  int16_t bx, by;

  uint16_t digitPairW, digitPairH;
  uint16_t colonW, colonH;

  tft.getTextBounds(
    "00",
    0, 0,
    &bx, &by,
    &digitPairW,
    &digitPairH
  );

  tft.getTextBounds(
    ":",
    0, 0,
    &bx, &by,
    &colonW,
    &colonH
  );

  const int totalW =
    (digitPairW * 3) +
    (colonW * 2) +
    (gap * 4);

  const int startX =
    (320 - totalW) / 2;

  const int hourX = startX;

  const int colon1X =
    hourX + digitPairW + gap;

  const int minuteX =
    colon1X + colonW + gap;

  const int colon2X =
    minuteX + digitPairW + gap;

  const int secondX =
    colon2X + colonW + gap;

  bool firstDraw =
    (currentDisplayedTime[0] == '\0');

  tft.setTextColor(
    TIME_CHARCOAL,
    BG_WHITE
  );

  if (firstDraw) {

    tft.fillRect(
      0, 82, 320, 53, BG_WHITE
    );

    tft.setCursor(colon1X, baselineY);
    tft.print(":");

    tft.setCursor(colon2X, baselineY);
    tft.print(":");
  }

  char field[3];

  field[2] = '\0';

  // HOURS

  if (
    firstDraw ||
    currentDisplayedTime[0] != newTime[0] ||
    currentDisplayedTime[1] != newTime[1]
  ) {

    field[0] = newTime[0];
    field[1] = newTime[1];

    drawClockField(
      field,
      hourX,
      baselineY,
      digitPairW
    );
  }

  // MINUTES

  if (
    firstDraw ||
    currentDisplayedTime[3] != newTime[3] ||
    currentDisplayedTime[4] != newTime[4]
  ) {

    field[0] = newTime[3];
    field[1] = newTime[4];

    drawClockField(
      field,
      minuteX,
      baselineY,
      digitPairW
    );
  }

  // SECONDS

  if (
    firstDraw ||
    currentDisplayedTime[6] != newTime[6] ||
    currentDisplayedTime[7] != newTime[7]
  ) {

    field[0] = newTime[6];
    field[1] = newTime[7];

    drawClockField(
      field,
      secondX,
      baselineY,
      digitPairW
    );
  }

  strncpy(
    currentDisplayedTime,
    newTime,
    sizeof(currentDisplayedTime) - 1
  );

  currentDisplayedTime[8] = '\0';
}
