#include <Adafruit_GFX.h>
#include <MCUFRIEND_kbv.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>

MCUFRIEND_kbv tft;

#define BG_WHITE      0xFFFF
#define TIME_CHARCOAL 0x3186
#define BRAND_BLUE    0x0193
#define WARN_CRIMSON  0xC800
#define OK_GREEN      0x05E0
#define LIGHT_GREY    0xDEFB

#define LOGO_WIDTH  80
#define LOGO_HEIGHT 29

// Keep the original 80x29 logo bytes here.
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

void drawDigiTechLogo(int x, int y) {
  tft.drawBitmap(x, y, digitech_logo, LOGO_WIDTH, LOGO_HEIGHT, BRAND_BLUE, BG_WHITE);
}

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

// SYNC packet is staged and applied at the next PPS edge.
bool pendingSync = false;
int pendingHh = 0;
int pendingMm = 0;
int pendingSs = 0;

// Health state from GPS/E22 transmitter Arduino.
bool gpsOK = false;
bool txOK = false;
bool loraStatusReceived = false;
bool loraFaultActive = false;
// Startup retries are not a runtime LoRa failure until LoRa has succeeded once.
bool loraEverOk = false;
// Latch GPS failure so a later LORA_OK cannot briefly draw the main page first.
bool gpsFaultActive = false;
// GPS_FAIL is debounced: only become a visible SYSTEM FAILURE if it remains
// unresolved for the full grace period. LoRa failures remain immediate.
bool gpsFailurePending = false;
unsigned long gpsFailurePendingSince = 0;
char currentFailureReason[20] = "";
unsigned long loraInitStarted = 0;
unsigned long lastPpsReceived = 0;

// Hybrid clock: GPS PPS provides the reference, while the TFT Arduino's
// millis() timer keeps the displayed clock advancing smoothly even if a PPS
// serial message arrives a little late because the transmitter is busy.
unsigned long clockTickAnchorMs = 0;
bool clockTimerArmed = false;
const unsigned long CLOCK_TICK_MS = 1000UL;
// Only make a phase correction when serial PPS timing differs noticeably.
// Small UART/loop jitter is ignored so the display does not look jerky.
const unsigned long PPS_PHASE_CORRECTION_THRESHOLD_MS = 120UL;

// TFT also independently fails the system if PPS disappears after the clock starts.
const unsigned long PPS_DISPLAY_FAIL_TIMEOUT_MS = 5000UL;
// Do not show GPS SYSTEM FAILURE for a brief one-second GPS/PPS delay.
const unsigned long GPS_FAILURE_GRACE_MS = 5000UL;

// Permanent compact health box below the clock.
bool healthBoxDrawn = false;

unsigned long lastFlashTime = 0;
bool flashState = true;

char currentDisplayedTime[9] = "";
char serialLine[40];
uint8_t serialLineIndex = 0;

void drawCenteredText(const char *text, int baselineY, uint16_t color, uint8_t size = 1) {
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
  // Avoid redrawing the same failure repeatedly, but allow a higher-priority
  // LoRa failure to replace an already displayed GPS failure.
  if (systemState == SYSTEM_FAILED && strcmp(currentFailureReason, reason) == 0) return;

  strncpy(currentFailureReason, reason, sizeof(currentFailureReason) - 1);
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

  // Thin separator line under header.
  tft.drawFastHLine(12, 48, 296, LIGHT_GREY);

  drawCenteredText("INFRA DIGITECH", 229, BRAND_BLUE);

  currentDisplayedTime[0] = '\0';
  healthBoxDrawn = false;
  drawHealthStatusBox();
}

void drawHealthStatusBox() {
  if (systemState == SYSTEM_FAILED || systemState == BOOT_SPLASH || systemState == LORA_INITIALIZING) return;

  const int x = 62;
  const int y = 145;
  const int w = 196;
  const int h = 36;

  // One clean combined status line: GPS OK | TX OK
  tft.fillRoundRect(x, y, w, h, 6, BG_WHITE);
  tft.drawRoundRect(x, y, w, h, 6, LIGHT_GREY);

  tft.setFont(&FreeSansBold12pt7b);
  tft.setTextSize(1);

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
}

void enterGpsAcquiringMode() {
  systemState = GPS_ACQUIRING;
  drawStaticUI();
  timeInitialized = false;
  clockTimerArmed = false;
  pendingSync = false;

  // Draw once and leave it steady; repeated flashing caused TFT flicker.
  tft.fillRect(0, 86, 320, 52, BG_WHITE);
  drawCenteredText("GPS CONNECTING..", 120, WARN_CRIMSON);
}

void enterRunningMode() {
  systemState = RUNNING;
  drawStaticUI();
  formatAndDisplayTime();
}

void refreshHealthStatusBox() {
  if (systemState == RUNNING || systemState == GPS_ACQUIRING) {
    drawHealthStatusBox();
  }
}

bool parseSixDigitTime(const char *timeText, int &outH, int &outM, int &outS) {
  if (strlen(timeText) != 6) return false;

  for (uint8_t i = 0; i < 6; i++) {
    if (timeText[i] < '0' || timeText[i] > '9') return false;
  }

  outH = (timeText[0] - '0') * 10 + (timeText[1] - '0');
  outM = (timeText[2] - '0') * 10 + (timeText[3] - '0');
  outS = (timeText[4] - '0') * 10 + (timeText[5] - '0');

  return outH <= 23 && outM <= 59 && outS <= 59;
}

void stageReceivedTime(const char *timeText) {
  int h, m, s;
  if (!parseSixDigitTime(timeText, h, m, s)) return;

  pendingHh = h;
  pendingMm = m;
  pendingSs = s;
  pendingSync = true;
}

void incrementOneSecond() {
  ss++;
  if (ss >= 60) {
    ss = 0;
    mm++;
    if (mm >= 60) {
      mm = 0;
      hh++;
      if (hh >= 24) hh = 0;
    }
  }
}

void handlePps() {
  unsigned long now = millis();
  lastPpsReceived = now;

  // A SYNC value represents the time at this PPS edge. Apply it exactly here,
  // then arm the local 1-second timer from the same reference point.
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

  if (!timeInitialized || systemState != RUNNING || !clockTimerArmed) return;

  // PPS is used as a phase reference, not as the thing that increments the
  // display. The local timer does that. This prevents UART/LoRa work on the TX
  // from making the visible clock pause or jump.
  unsigned long sinceAnchor = (unsigned long)(now - clockTickAnchorMs);
  unsigned long phase = sinceAnchor % CLOCK_TICK_MS;

  // Distance from this PPS arrival to the nearest local one-second boundary.
  unsigned long distanceToBoundary = phase;
  if (phase > (CLOCK_TICK_MS / 2UL)) distanceToBoundary = CLOCK_TICK_MS - phase;

  if (distanceToBoundary > PPS_PHASE_CORRECTION_THRESHOLD_MS) {
    // Correct phase gradually instead of snapping the display. This keeps the
    // clock visually smooth even if a serial PPS message itself arrives late.
    long phaseError = (phase <= (CLOCK_TICK_MS / 2UL))
                        ? (long)phase
                        : (long)phase - (long)CLOCK_TICK_MS;

    const long MAX_PHASE_NUDGE_MS = 8L;
    if (phaseError > MAX_PHASE_NUDGE_MS) phaseError = MAX_PHASE_NUDGE_MS;
    if (phaseError < -MAX_PHASE_NUDGE_MS) phaseError = -MAX_PHASE_NUDGE_MS;

    // Positive error = local boundary occurred too early, move it slightly later.
    // Negative error = local boundary is late, move it slightly earlier.
    clockTickAnchorMs = (unsigned long)((long)clockTickAnchorMs + phaseError);
  }
}

void serviceLocalClock() {
  if (!timeInitialized || systemState != RUNNING || !clockTimerArmed) return;

  unsigned long now = millis();
  unsigned long elapsed = (unsigned long)(now - clockTickAnchorMs);
  if (elapsed < CLOCK_TICK_MS) return;

  // Catch up if the TFT spent more than a second drawing or processing serial.
  // Advancing the anchor by exact 1000 ms steps avoids cumulative drift caused
  // by loop execution time.
  unsigned long ticks = elapsed / CLOCK_TICK_MS;
  clockTickAnchorMs += ticks * CLOCK_TICK_MS;

  while (ticks--) {
    incrementOneSecond();
  }

  formatAndDisplayTime();
}

void processSerialLine(const char *line) {
  if (strcmp(line, "LORA_INIT") == 0) return;

  if (strcmp(line, "LORA_OK") == 0) {
    loraStatusReceived = true;
    txOK = true;
    loraEverOk = true;

    // The GPS transmitter actively retries/reconfigures the E22 after a
    // disconnect. Mirror that behavior here: a later LORA_OK must recover
    // the TFT instead of leaving it permanently on a failure screen.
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
        // Never flash the main page if GPS already failed during startup.
        if (gpsFaultActive) showSystemFailure("GPS FAILED");
        else enterGpsAcquiringMode();
      }
    }
    return;
  }

  if (strcmp(line, "LORA_FAIL") == 0) {
    loraStatusReceived = true;
    txOK = false;

    // Before the first successful LORA_OK, a failed E22 configuration attempt
    // is only a startup retry. Do not flash SYSTEM FAILURE for this.
    if (!loraEverOk) {
      loraFaultActive = false;
      return;
    }

    // After LoRa has worked once, any later LORA_FAIL is a real runtime fault
    // and has priority over every GPS state.
    loraFaultActive = true;
    timeInitialized = false;
    clockTimerArmed = false;
    pendingSync = false;
    showSystemFailure("LORA FAILED");
    return;
  }

  if (strcmp(line, "GPS_SEARCHING") == 0) {
    // Never let GPS searching overwrite/change the LoRa failure page.
    if (loraFaultActive) return;

    gpsOK = false;
    gpsFaultActive = false;
    gpsFailurePending = false;
    refreshHealthStatusBox();
    if (systemState == LORA_INITIALIZING && txOK) enterGpsAcquiringMode();
    return;
  }

  if (strcmp(line, "GPS_OK") == 0) {
    gpsOK = true;
    gpsFaultActive = false;
    gpsFailurePending = false;

    // GPS failure is recoverable. After the transmitter reports GPS_OK,
    // return to acquisition mode and wait for its fresh SYNC + PPS pair.
    if (systemState == SYSTEM_FAILED && !loraFaultActive) {
      enterGpsAcquiringMode();
    } else if (!loraFaultActive) {
      refreshHealthStatusBox();
    }
    return;
  }

  if (strcmp(line, "GPS_FAIL") == 0) {
    gpsOK = false;

    // While RUNNING, the TX has already waited the full 5-second PPS timeout,
    // so show the fault immediately. During startup/acquisition, however, a
    // GPS module may simply power up a little later; give it a 5-second grace.
    if (timeInitialized || systemState == RUNNING) {
      gpsFailurePending = false;
      gpsFaultActive = true;
      timeInitialized = false;
      clockTimerArmed = false;
      pendingSync = false;
      if (!loraFaultActive && loraEverOk) showSystemFailure("GPS FAILED");
    } else if (!gpsFailurePending) {
      gpsFailurePending = true;
      gpsFailurePendingSince = millis();
    }
    return;
  }

  if (strcmp(line, "PPS") == 0) {
    handlePps();
    return;
  }

  if (strncmp(line, "SYNC:", 5) == 0) {
    // Normal clock progression is PPS-only. The TX still sends a scheduled
    // SYNC every minute, but applying it while RUNNING can cause a visible
    // jump if the transmit window lands slightly early/late. Only accept SYNC
    // when the clock is not yet initialized (startup or GPS recovery).
    if (!timeInitialized || systemState != RUNNING) {
      stageReceivedTime(line + 5);
    }
    return;
  }

  if (strcmp(line, "HEALTH:GPS_OK,TX_OK") == 0) {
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

  // Backward compatibility with an older transmitter that sends plain HHMMSS.
  if (strlen(line) == 6) {
    stageReceivedTime(line);
  }
}

void readSerialInput() {
  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c == '\r') continue;

    if (c == '\n') {
      serialLine[serialLineIndex] = '\0';
      if (serialLineIndex > 0) processSerialLine(serialLine);
      serialLineIndex = 0;
    } else if (serialLineIndex < sizeof(serialLine) - 1) {
      serialLine[serialLineIndex++] = c;
    } else {
      serialLineIndex = 0;
    }
  }
}

void setup() {
  Serial.begin(9600);

  uint16_t ID = tft.readID();
  if (ID == 0xD3D3) ID = 0x9481;
  tft.begin(ID);
  tft.setRotation(1);

  showManufacturerScreen();

  unsigned long splashStart = millis();
  while ((unsigned long)(millis() - splashStart) < 2000UL) {
    readSerialInput();
  }

  // A real GPS failure may arrive while the manufacturer splash is visible.
  // Do not overwrite that failure with the initialization screen.
  if (systemState == SYSTEM_FAILED) return;

  systemState = LORA_INITIALIZING;
  loraInitStarted = millis();
  if (loraFaultActive) {
    tft.fillScreen(BG_WHITE);
    drawCenteredText("TX / LORA FAILED", 82, WARN_CRIMSON);
    drawCenteredText("Reconnecting...", 120, TIME_CHARCOAL);
    drawDigiTechLogo((320 - LOGO_WIDTH) / 2, 158);
  } else {
    showTransmitterInitializing();
  }

  // LORA_OK may have arrived during the manufacturer splash. Do not lose it.
  unsigned long initScreenStart = millis();
  while ((unsigned long)(millis() - initScreenStart) < 600UL) {
    readSerialInput();
    if (systemState == SYSTEM_FAILED) return;
  }

  if (loraStatusReceived && txOK && systemState == LORA_INITIALIZING) {
    if (gpsFaultActive) showSystemFailure("GPS FAILED");
    else enterGpsAcquiringMode();
  }
}

void loop() {
  readSerialInput();
  serviceLocalClock();

  // GPS failure is deliberately delayed by 5 seconds. This covers short PPS
  // jitter/reacquisition gaps and also gives a GPS that powers up slightly
  // later than the rest of the system time to appear before faulting.
  if (gpsFailurePending && !loraFaultActive &&
      (unsigned long)(millis() - gpsFailurePendingSince) >= GPS_FAILURE_GRACE_MS) {
    gpsFailurePending = false;
    gpsFaultActive = true;
    timeInitialized = false;
    clockTimerArmed = false;
    pendingSync = false;

    if (loraEverOk) {
      showSystemFailure("GPS FAILED");
    }
  }

  if (systemState == SYSTEM_FAILED) return;

  if (systemState == LORA_INITIALIZING) {
    if (!loraFaultActive &&
        (unsigned long)(millis() - loraInitStarted) > 10000UL) {
      // No status at all for 10 s: show the same recoverable LoRa screen.
      loraFaultActive = true;
      txOK = false;
      tft.fillScreen(BG_WHITE);
      drawCenteredText("TX / LORA FAILED", 82, WARN_CRIMSON);
      drawCenteredText("Reconnecting...", 120, TIME_CHARCOAL);
      drawDigiTechLogo((320 - LOGO_WIDTH) / 2, 158);
    }
    return;
  }

  // Once the clock has started, PPS is mandatory. This is a second watchdog
  // in addition to the GPS Arduino's own PPS watchdog.
  if (timeInitialized &&
      (unsigned long)(millis() - lastPpsReceived) > PPS_DISPLAY_FAIL_TIMEOUT_MS) {
    gpsOK = false;
    gpsFaultActive = true;
    gpsFailurePending = false;
    timeInitialized = false;
    clockTimerArmed = false;
    pendingSync = false;
    showSystemFailure("GPS FAILED");
    return;
  }

  if (systemState == GPS_ACQUIRING && !timeInitialized) {
    // Keep the acquisition message steady to avoid visible flicker.
    // drawStaticUI() clears this region when entering the state, so no
    // repeated erase/redraw is needed in loop().
    if (!healthBoxDrawn) {
      drawHealthStatusBox();
    }
  }
}

void formatAndDisplayTime() {
  char timeBuffer[9];
  snprintf(timeBuffer, sizeof(timeBuffer), "%02d:%02d:%02d", hh, mm, ss);
  updateTimeDisplay(timeBuffer);
}

void drawClockField(const char *field, int x, int baselineY, int clearW) {
  // Use the native 18pt font rather than scaling the 12pt font. It renders
  // smoother and keeps the clock crisp while only the changed field is erased.
  tft.fillRect(x - 3, baselineY - 38, clearW + 6, 47, BG_WHITE);
  tft.setFont(&FreeSansBold18pt7b);
  tft.setTextSize(1);
  tft.setTextColor(TIME_CHARCOAL, BG_WHITE);
  tft.setCursor(x, baselineY);
  tft.print(field);
}

void updateTimeDisplay(const char *newTime) {
  // Clock is deliberately higher on the screen. Positions are calculated from
  // the actual 18pt font metrics so HH:MM:SS remains centered.
  const int baselineY = 126;
  const int gap = 5;

  tft.setFont(&FreeSansBold18pt7b);
  tft.setTextSize(1);

  int16_t bx, by;
  uint16_t digitPairW, digitPairH, colonW, colonH;
  tft.getTextBounds("00", 0, 0, &bx, &by, &digitPairW, &digitPairH);
  tft.getTextBounds(":", 0, 0, &bx, &by, &colonW, &colonH);

  const int totalW = (digitPairW * 3) + (colonW * 2) + (gap * 4);
  const int startX = (320 - totalW) / 2;

  const int hourX   = startX;
  const int colon1X = hourX + digitPairW + gap;
  const int minuteX = colon1X + colonW + gap;
  const int colon2X = minuteX + digitPairW + gap;
  const int secondX = colon2X + colonW + gap;

  bool firstDraw = (currentDisplayedTime[0] == '\0');

  tft.setTextColor(TIME_CHARCOAL, BG_WHITE);

  if (firstDraw) {
    // Clear the clock band once only. Subsequent PPS updates erase only the
    // digit pair that changed, eliminating the once-per-second white flash.
    tft.fillRect(0, 82, 320, 53, BG_WHITE);
    tft.setCursor(colon1X, baselineY);
    tft.print(":");
    tft.setCursor(colon2X, baselineY);
    tft.print(":");
  }

  char field[3];
  field[2] = '\0';

  if (firstDraw || currentDisplayedTime[0] != newTime[0] || currentDisplayedTime[1] != newTime[1]) {
    field[0] = newTime[0];
    field[1] = newTime[1];
    drawClockField(field, hourX, baselineY, digitPairW);
  }

  if (firstDraw || currentDisplayedTime[3] != newTime[3] || currentDisplayedTime[4] != newTime[4]) {
    field[0] = newTime[3];
    field[1] = newTime[4];
    drawClockField(field, minuteX, baselineY, digitPairW);
  }

  if (firstDraw || currentDisplayedTime[6] != newTime[6] || currentDisplayedTime[7] != newTime[7]) {
    field[0] = newTime[6];
    field[1] = newTime[7];
    drawClockField(field, secondX, baselineY, digitPairW);
  }

  strncpy(currentDisplayedTime, newTime, sizeof(currentDisplayedTime));
  currentDisplayedTime[8] = '\0';
}