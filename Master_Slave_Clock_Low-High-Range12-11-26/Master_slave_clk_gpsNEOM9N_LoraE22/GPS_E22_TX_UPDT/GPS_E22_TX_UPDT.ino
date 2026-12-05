#include <Wire.h>
#include <SoftwareSerial.h>
#include <SparkFun_Ublox_Arduino_Library.h>

SFE_UBLOX_GPS myGPS;

// ============================================================
// USER SETTINGS
// ============================================================
const int TRANSMIT_INTERVAL_MINUTES = 1;
const float FIRE_BEFORE_00_MS = 895.0;

// Give GPS up to 30 minutes to obtain valid time + PPS.
const unsigned long GPS_ACQUIRE_TIMEOUT_MS = 30UL * 60UL * 1000UL;

// Once running, loss of PPS for this long means GPS failure.
const unsigned long PPS_FAIL_TIMEOUT_MS = 5000UL;

// Report GPS/LoRa health to the TFT every 30 seconds.
const unsigned long HEALTH_REPORT_INTERVAL_MS = 30UL * 1000UL;

// Retry a disconnected/re-powered E22 quickly instead of waiting for the
// 30-second health report.
const unsigned long LORA_RETRY_INTERVAL_MS = 1000UL;

// Retry GPS hardware after a disconnect/re-power.
const unsigned long GPS_RETRY_INTERVAL_MS = 1000UL;

// ============================================================
// TRANSMIT TIMING
// ============================================================
const float TARGET_SEC_FLOAT = 60.0 - (FIRE_BEFORE_00_MS / 1000.0);
const int PPS_TARGET_SEC = (int)TARGET_SEC_FLOAT;
const int GPS_TRIGGER_SEC = PPS_TARGET_SEC - 1;
const unsigned long WAIT_TIME_MICROS =
  (unsigned long)((TARGET_SEC_FLOAT - PPS_TARGET_SEC) * 1000000.0);

// ============================================================
// GPS PPS
// ============================================================
const byte PPS_PIN = 2; // Must be an interrupt-capable pin on the Arduino.
volatile unsigned long ppsCounter = 0;
unsigned long handledPpsCounter = 0;
unsigned long lastPpsMillis = 0;

// ============================================================
// CLOCK / GPS STATE
// ============================================================
int hh = 0, mm = 0, ss = 0;
bool gpsTimeAcquired = false;
bool gpsFailed = false;
bool firstTransmitDone = false;
unsigned long gpsAcquireStarted = 0;
unsigned long lastHealthReport = 0;
unsigned long lastGpsRetry = 0;
bool recoveringGps = false;
// Keep GPS failure latched on the TFT until valid time + PPS really return.
bool gpsRecoveryPending = false;

// Prevent more than one scheduled transmission for the same target minute.
int lastTransmitMinuteOfDay = -1;

char preparedMessage[7];

// ============================================================
// E22 LoRa
// ============================================================
#define E22_RX   8
#define E22_TX   9
#define E22_AUX  7
#define E22_M0   6
#define E22_M1   5

SoftwareSerial E22(E22_RX, E22_TX);

bool loraInitialized = false;
unsigned long lastLoraRetry = 0;

const uint8_t E22_CONFIG[] = {
  0xC0, 0x00, 0x09,
  0x00, 0x00, 0x00, 0x62, 0x00, 0x12, 0x03, 0x00, 0x00
};

void ppsHandler() {
  ppsCounter++;
}

void convertToIST(int &hours, int &minutes) {
  minutes += 30;
  hours += 5;
  if (minutes >= 60) {
    minutes -= 60;
    hours++;
  }
  if (hours >= 24) hours -= 24;
}

bool waitForAux(unsigned long timeoutMs = 1200UL) {
  unsigned long start = millis();
  while (digitalRead(E22_AUX) == LOW) {
    if ((unsigned long)(millis() - start) >= timeoutMs) return false;
    delay(2);
  }
  delay(5);
  return true;
}

void setConfigMode() {
  digitalWrite(E22_M0, LOW);
  digitalWrite(E22_M1, HIGH);
  delay(20);
  waitForAux();
  delay(20);
}

void setNormalMode() {
  digitalWrite(E22_M0, LOW);
  digitalWrite(E22_M1, LOW);
  delay(20);
  waitForAux();
  delay(20);
}

bool configureE22() {
  if (!waitForAux(1200)) return false;

  setConfigMode();
  if (!waitForAux(1200)) return false;

  while (E22.available()) E22.read();

  E22.write(E22_CONFIG, sizeof(E22_CONFIG));
  E22.flush();

  unsigned long start = millis();
  uint8_t response[12];
  uint8_t count = 0;

  while ((unsigned long)(millis() - start) < 800UL && count < sizeof(response)) {
    if (E22.available()) response[count++] = E22.read();
  }

  if (!waitForAux(1200)) return false;

  setNormalMode();
  if (!waitForAux(1200)) return false;

  return count >= 3;
}

bool loraHealthy() {
  // AUX HIGH = module is powered and not busy. Only report healthy after the
  // module has also completed our configuration sequence.
  return loraInitialized && waitForAux(350UL);
}

void markLoraFailed() {
  if (loraInitialized) Serial.println(F("LORA_FAIL"));
  loraInitialized = false;
}

void serviceLoraRecovery(bool forceNow = false) {
  if (loraInitialized) {
    // Detect a powered-off/disconnected module quickly.
    if (!waitForAux(120UL)) {
      markLoraFailed();
      lastLoraRetry = 0;
    }
    return;
  }

  unsigned long now = millis();
  if (!forceNow && lastLoraRetry != 0 &&
      (unsigned long)(now - lastLoraRetry) < LORA_RETRY_INTERVAL_MS) return;

  lastLoraRetry = now;
  Serial.println(F("LORA_INIT"));

  if (configureE22()) {
    loraInitialized = true;
    Serial.println(F("LORA_OK"));
    // Push the current GPS state immediately so the TFT recovers without
    // waiting for the next 30-second health report.
    if (gpsTimeAcquired && !gpsFailed && !gpsRecoveryPending) Serial.println(F("GPS_OK"));
    else if (!gpsTimeAcquired && !gpsFailed && !gpsRecoveryPending) Serial.println(F("GPS_SEARCHING"));
    else Serial.println(F("GPS_FAIL"));
  } else {
    Serial.println(F("LORA_FAIL"));
  }
}

void sendFailure(const __FlashStringHelper *reason) {
  Serial.println(reason);
}

void reportHealth(bool forceReport = false) {
  unsigned long now = millis();
  if (!forceReport && (unsigned long)(now - lastHealthReport) < HEALTH_REPORT_INTERVAL_MS) return;

  lastHealthReport = now;

  serviceLoraRecovery();
  bool txOK = loraHealthy();
  bool gpsOK = gpsTimeAcquired && !gpsFailed && !gpsRecoveryPending &&
               ((unsigned long)(now - lastPpsMillis) <= PPS_FAIL_TIMEOUT_MS);

  if (!txOK) {
    Serial.println(F("LORA_FAIL"));
    return;
  }

  Serial.println(F("LORA_OK"));

  if (gpsOK) {
    Serial.println(F("GPS_OK"));
    Serial.println(F("HEALTH:GPS_OK,TX_OK"));
  } else if (!gpsTimeAcquired && !gpsFailed && !gpsRecoveryPending) {
    Serial.println(F("GPS_SEARCHING"));
  } else {
    Serial.println(F("GPS_FAIL"));
  }
}

void handleNewPps() {
  unsigned long snapshot;
  noInterrupts();
  snapshot = ppsCounter;
  interrupts();

  if (snapshot == handledPpsCounter) return;

  // Collapse any accumulated pulses to the newest one. Under normal operation
  // there is exactly one pulse per second.
  handledPpsCounter = snapshot;
  lastPpsMillis = millis();

  // After the first time synchronization has been transmitted, forward every
  // PPS edge to the TFT. The TFT uses these pulses as its one-second clock.
  if (firstTransmitDone) {
    Serial.println(F("PPS"));
  }
}



bool initializeGpsHardware() {
  if (!myGPS.begin(Wire)) return false;

  myGPS.setI2COutput(COM_TYPE_UBX);
  myGPS.setNavigationFrequency(1);
  return true;
}

void sendRecoverySyncForNextPps() {
  int syncH = hh;
  int syncM = mm;
  int syncS = ss + 1;

  if (syncS >= 60) {
    syncS = 0;
    syncM++;
    if (syncM >= 60) {
      syncM = 0;
      syncH++;
      if (syncH >= 24) syncH = 0;
    }
  }

  char syncMessage[7];
  snprintf(syncMessage, sizeof(syncMessage), "%02d%02d%02d", syncH, syncM, syncS);
  Serial.print(F("SYNC:"));
  Serial.println(syncMessage);

  // Allow PPS forwarding immediately after the recovery sync.
  firstTransmitDone = true;
}

bool gpsHasValidTime() {
  if (!myGPS.getPVT()) return false;
  if (!myGPS.getTimeValid()) return false;
  if (myGPS.getYear() <= 2025) return false;

  hh = myGPS.getHour();
  mm = myGPS.getMinute();
  ss = myGPS.getSecond();
  convertToIST(hh, mm);
  return true;
}

void setup() {
  Serial.begin(9600);     // Serial link to rece_tft Arduino
  E22.begin(9600);

  pinMode(E22_AUX, INPUT);
  pinMode(E22_M0, OUTPUT);
  pinMode(E22_M1, OUTPUT);

  pinMode(PPS_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(PPS_PIN), ppsHandler, RISING);

  delay(500);

  // Try once at boot, but NEVER hard-lock here. If the E22 is unplugged or
  // still powering up, loop() will retry it automatically every 1 second.
  serviceLoraRecovery(true);

  Wire.begin();
  Wire.setClock(400000);

  if (!initializeGpsHardware()) {
    gpsFailed = true;
    recoveringGps = true;
    gpsRecoveryPending = true;
    lastGpsRetry = millis();
    Serial.println(F("GPS_FAIL"));
  } else {
    gpsFailed = false;
    gpsRecoveryPending = false;
    Serial.println(F("GPS_SEARCHING"));
  }

  gpsAcquireStarted = millis();
  lastHealthReport = millis();
}

void loop() {
  handleNewPps();
  serviceLoraRecovery();

  // If GPS failed or was physically disconnected, actively retry the GPS
  // hardware. This also recovers from a module that is unplugged/re-powered.
  if (gpsFailed) {
    unsigned long now = millis();
    if (lastGpsRetry == 0 ||
        (unsigned long)(now - lastGpsRetry) >= GPS_RETRY_INTERVAL_MS) {
      lastGpsRetry = now;

      if (initializeGpsHardware()) {
        // Hardware responding again is NOT enough to clear the failure page.
        // Allow acquisition to resume, but keep recovery pending until both
        // valid GPS time and a fresh PPS are confirmed.
        gpsFailed = false;
        gpsTimeAcquired = false;
        gpsRecoveryPending = true;
        gpsAcquireStarted = now;
      }
    }

    if (gpsFailed) {
      reportHealth();
      delay(5);
      return;
    }
  }

  // ----------------------------------------------------------
  // STARTUP / RECOVERY GPS ACQUISITION: maximum 30 minutes
  // Require both valid GPS time and a real PPS pulse.
  // ----------------------------------------------------------
  if (!gpsTimeAcquired) {
    bool validTimeNow = gpsHasValidTime();
    bool recentPps = (lastPpsMillis != 0) &&
                     ((unsigned long)(millis() - lastPpsMillis) <= PPS_FAIL_TIMEOUT_MS);

    if (validTimeNow && recentPps) {
      gpsTimeAcquired = true;
      gpsFailed = false;
      gpsRecoveryPending = false;
      Serial.println(F("GPS_OK"));

      // After a real GPS failure, immediately give the TFT a fresh clock
      // value instead of waiting for the next scheduled LoRa transmission.
      // The TFT applies this value on the next PPS edge, so send +1 second.
      if (recoveringGps) {
        sendRecoverySyncForNextPps();
        recoveringGps = false;
      }

      reportHealth(true);
    } else if ((unsigned long)(millis() - gpsAcquireStarted) >= GPS_ACQUIRE_TIMEOUT_MS) {
      gpsFailed = true;
      recoveringGps = true;
      gpsRecoveryPending = true;
      lastGpsRetry = 0;
      Serial.println(F("GPS_FAIL"));
      reportHealth(true);
      return;
    }

    reportHealth();
    delay(20);
    return;
  }

  // ----------------------------------------------------------
  // RUNNING GPS WATCHDOG: PPS is the primary health signal.
  // ----------------------------------------------------------
  if ((unsigned long)(millis() - lastPpsMillis) > PPS_FAIL_TIMEOUT_MS) {
    gpsFailed = true;
    gpsTimeAcquired = false;
    recoveringGps = true;
    gpsRecoveryPending = true;
    lastGpsRetry = 0;
    Serial.println(F("GPS_FAIL"));
    reportHealth(true);
    delay(100);
    return;
  }

  // Update GPS time for transmit scheduling. Clock display itself is driven
  // by forwarded PPS after the first transmit.
  if (myGPS.getPVT()) {
    hh = myGPS.getHour();
    mm = myGPS.getMinute();
    ss = myGPS.getSecond();
    convertToIST(hh, mm);

    if (ss == GPS_TRIGGER_SEC) {
      int target_mm = mm + 1;
      int target_hh = hh;

      if (target_mm >= 60) {
        target_mm = 0;
        target_hh++;
        if (target_hh >= 24) target_hh = 0;
      }

      int targetMinuteOfDay = target_hh * 60 + target_mm;

      if ((target_mm % TRANSMIT_INTERVAL_MINUTES == 0) &&
          (targetMinuteOfDay != lastTransmitMinuteOfDay)) {

        snprintf(preparedMessage, sizeof(preparedMessage), "%02d%02d00", target_hh, target_mm);

        if (!loraHealthy()) {
          markLoraFailed();
          serviceLoraRecovery(true);
          return;
        }

        // Wait for the PPS at PPS_TARGET_SEC.
        unsigned long startCount;
        noInterrupts();
        startCount = ppsCounter;
        interrupts();

        unsigned long waitStart = millis();
        while (true) {
          unsigned long nowCount;
          noInterrupts();
          nowCount = ppsCounter;
          interrupts();

          if (nowCount != startCount) break;
          if ((unsigned long)(millis() - waitStart) > PPS_FAIL_TIMEOUT_MS) {
            gpsFailed = true;
            gpsTimeAcquired = false;
            recoveringGps = true;
            gpsRecoveryPending = true;
            lastGpsRetry = 0;
            Serial.println(F("GPS_FAIL"));
            return;
          }
        }

        // Timestamp this PPS immediately for the watchdog. Do NOT silently
        // consume it: on normal minute transmissions the TFT clock is already
        // running, so this edge must still advance 57->58->59 normally.
        lastPpsMillis = millis();
        noInterrupts();
        handledPpsCounter = ppsCounter;
        interrupts();
        if (firstTransmitDone) {
          Serial.println(F("PPS"));
        }

        unsigned long startMicros = micros();
        while ((unsigned long)(micros() - startMicros) < WAIT_TIME_MICROS) {
          // Intentional timing spin.
        }

        // Actual LoRa packet remains the original HHMMSS format.
        E22.print(preparedMessage);
        E22.print("\r\n");

        // Tell the TFT to stage this exact time. It applies it on the NEXT PPS,
        // so the displayed 00 second begins on the true PPS boundary.
        Serial.print(F("SYNC:"));
        Serial.println(preparedMessage);

        firstTransmitDone = true;
        lastTransmitMinuteOfDay = targetMinuteOfDay;
      }
    }
  }

  reportHealth();
}