#include <Arduino.h>
#include <Wire.h>
#include <EEPROM.h>
#include <RTClib.h>
#include <DMD2.h>
#include <fonts/SystemFont5x7.h>
#include <fonts/Arial_Black_16.h>


// ================================================================
// Arduino UNO + 3 x P10 DMD Countdown
// EEPROM + DS3231 RTC Persistence
//
// UART:
//   UNO RX / D0 <--- ESP8266 TX0 / GPIO1
//   GND         ---> GND
//
// DS3231:
//   VCC -> 5V
//   GND -> GND
//   SDA -> A4
//   SCL -> A5
//
// Commands:
//   SET,300
//   START
//   PAUSE
//   RESET
//
// Default on first use:
//   0 Days 00:00:00
//
// Behavior:
//   SET   = stores new base duration
//   START = stores RTC finish time
//   PAUSE = stores remaining time
//   RESET = restores base duration
//
// If power goes OFF while running:
//   DS3231 continues keeping time.
//
// When power comes back:
//   Countdown resumes from the correct remaining time.
// ================================================================


// ================================================================
// HARDWARE CONFIGURATION
// ================================================================

static const uint8_t PANELS_WIDE = 3;
static const uint8_t PANELS_HIGH = 2;

static const uint8_t BUZZER_PIN = 2;

static const uint32_t LINK_BAUD = 9600UL;


// ================================================================
// DISPLAY / ALARM CONFIGURATION
// ================================================================

static const uint32_t STARTUP_DISPLAY_MS = 3000UL;
static const uint32_t ALARM_DURATION_MS = 3000UL;


// ================================================================
// BUZZER POLARITY
// ================================================================
// false = active LOW
// true  = active HIGH
static const bool BUZZER_ACTIVE_HIGH = false;


// ================================================================
// DISPLAY
// ================================================================
SPIDMD dmd(PANELS_WIDE, PANELS_HIGH);


// ================================================================
// RTC
// ================================================================
RTC_DS3231 rtc;
bool rtcAvailable = false;


// ================================================================
// MAXIMUM COUNTDOWN
// ================================================================
static const uint32_t MAX_SECONDS =
    9999UL * 86400UL +
    23UL   * 3600UL +
    59UL   * 60UL +
    59UL;


// ================================================================
// STRICT FIXED-GRID DISPLAY LAYOUT
// ================================================================
// Guarantees clean gaps and perfect alignment across 96 pixels

// Bounding Boxes for Header Backgrounds
static const uint8_t DAYS_L = 0;
static const uint8_t DAYS_R = 26;

static const uint8_t HOURS_L = 32;
static const uint8_t HOURS_R = 49;

static const uint8_t MINS_L = 55;
static const uint8_t MINS_R = 72;

static const uint8_t SECS_L = 78;
static const uint8_t SECS_R = 95;

// Exact Character X Coordinates for Digits & Colons
static const uint8_t X_DAYS_100 = 0;
static const uint8_t X_DAYS_10  = 9;
static const uint8_t X_DAYS_1   = 18;

static const uint8_t X_COLON1   = 28;

static const uint8_t X_HRS_10   = 32;
static const uint8_t X_HRS_1    = 41;

static const uint8_t X_COLON2   = 51;

static const uint8_t X_MIN_10   = 55;
static const uint8_t X_MIN_1    = 64;

static const uint8_t X_COLON3   = 74;

static const uint8_t X_SEC_10   = 78;
static const uint8_t X_SEC_1    = 87;


// ================================================================
// EEPROM DATA
// ================================================================
static const uint32_t EEPROM_MAGIC = 0x49444754UL;
static const uint16_t EEPROM_VERSION = 1;

enum TimerState : uint8_t
{
    TIMER_STOPPED = 0,
    TIMER_RUNNING = 1,
    TIMER_PAUSED = 2,
    TIMER_FINISHED = 3
};

struct PersistentData
{
    uint32_t magic;
    uint16_t version;
    uint8_t state;
    uint8_t reserved;
    uint32_t baseSeconds;
    uint32_t remainingSeconds;
    uint32_t finishUnix;
};

PersistentData savedData;


// ================================================================
// COUNTDOWN VARIABLES
// ================================================================
uint32_t baseSeconds = 0UL;
uint32_t remainingSeconds = 0UL;
bool running = false;
uint32_t finishUnix = 0;
uint32_t lastRtcCheckMs = 0;


// ================================================================
// LAST DISPLAYED VALUES
// ================================================================
uint32_t lastDays = 0xFFFFFFFFUL;
uint8_t lastHours = 255;
uint8_t lastMins = 255;
uint8_t lastSecs = 255;


// ================================================================
// ALARM
// ================================================================
bool alarmActive = false;
uint32_t alarmStartedMs = 0;


// ================================================================
// TEXT WIDTH & DRAWING (SystemFont5x7 - Headers Only)
// ================================================================
int textWidthCompact(const char *text)
{
    int width = 0;
    while (text && *text)
    {
        width += dmd.charWidth(*text, SystemFont5x7);
        ++text;
    }
    return width;
}

void drawCentered(const char *text, uint8_t left, uint8_t right, int y)
{
    if (!text) return;
    int region = (int)right - (int)left + 1;
    int width = textWidthCompact(text);
    int x = left;

    if (width < region) x += (region - width) / 2;

    while (*text && x <= right)
    {
        int cw = dmd.charWidth(*text, SystemFont5x7);
        dmd.drawChar(x, y, *text, GRAPHICS_ON, SystemFont5x7);
        x += cw;
        ++text;
    }
}


// ================================================================
// STRICT FIXED-GRID DIGIT DRAWING (For Arial_Black_16)
// ================================================================

void clearValueArea(uint8_t left, uint8_t right)
{
    // Clears the specific digit block without touching the colons
    dmd.drawFilledBox(left, 9, right, 31, GRAPHICS_OFF);
}

void drawFixedValue2(uint8_t val, uint8_t x10, uint8_t x1, uint8_t clearL, uint8_t clearR)
{
    clearValueArea(clearL, clearR);

    char buf[3];
    snprintf(buf, sizeof(buf), "%02u", (unsigned int)val);

    dmd.drawChar(x10, 12, buf[0], GRAPHICS_ON, Arial_Black_16);
    dmd.drawChar(x1,  12, buf[1], GRAPHICS_ON, Arial_Black_16);

    // ERASER LINE: Forces a strict 1-pixel gap by deleting any overlapping width
    dmd.drawLine(x1 - 1, 12, x1 - 1, 31, GRAPHICS_OFF);
}

void drawFixedDays(uint32_t val)
{
    clearValueArea(DAYS_L, DAYS_R);
    
    // Cap visual days at 999 to fit the panel
    if (val > 999) val = 999;

    char buf[6];
    
    if (val > 99) 
    {
        snprintf(buf, sizeof(buf), "%03lu", (unsigned long)val);
        dmd.drawChar(X_DAYS_100, 12, buf[0], GRAPHICS_ON, Arial_Black_16);
        dmd.drawChar(X_DAYS_10,  12, buf[1], GRAPHICS_ON, Arial_Black_16);
        dmd.drawChar(X_DAYS_1,   12, buf[2], GRAPHICS_ON, Arial_Black_16);
        
        // ERASER LINES for 3 digits
        dmd.drawLine(X_DAYS_10 - 1, 12, X_DAYS_10 - 1, 31, GRAPHICS_OFF);
        dmd.drawLine(X_DAYS_1 - 1,  12, X_DAYS_1 - 1,  31, GRAPHICS_OFF);
    }
    else if (val > 9) 
    {
        snprintf(buf, sizeof(buf), "%02lu", (unsigned long)val);
        dmd.drawChar(X_DAYS_10,  12, buf[0], GRAPHICS_ON, Arial_Black_16);
        dmd.drawChar(X_DAYS_1,   12, buf[1], GRAPHICS_ON, Arial_Black_16);
        
        // ERASER LINE for 2 digits
        dmd.drawLine(X_DAYS_1 - 1,  12, X_DAYS_1 - 1,  31, GRAPHICS_OFF);
    }
    else 
    {
        snprintf(buf, sizeof(buf), "%lu", (unsigned long)val);
        // Single digit gets aligned to the rightmost day slot
        dmd.drawChar(X_DAYS_1,   12, buf[0], GRAPHICS_ON, Arial_Black_16);
    }
}


// ================================================================
// STARTUP SCREEN
// ================================================================
void showStartupScreen()
{
    dmd.clearScreen();
    drawCentered("MFD BY", 0, 95, 0);
    drawCentered("INFRA DIGITECH", 0, 95, 9);
    delay(STARTUP_DISPLAY_MS);
}


// ================================================================
// STATIC DISPLAY LAYOUT
// ================================================================
void drawStaticLayout()
{
    dmd.clearScreen();

    // Headers perfectly centered over their respective digit blocks
    drawCentered("Days", DAYS_L, DAYS_R, 0);
    drawCentered("Hrs", HOURS_L, HOURS_R, 0);
    drawCentered("Min", MINS_L, MINS_R, 0);
    drawCentered("Sec", SECS_L, SECS_R, 0);

    // Hard-coded Colon locations (safe from overlapping)
    dmd.drawChar(X_COLON1, 12, ':', GRAPHICS_ON, Arial_Black_16);
    dmd.drawChar(X_COLON2, 12, ':', GRAPHICS_ON, Arial_Black_16);
    dmd.drawChar(X_COLON3, 12, ':', GRAPHICS_ON, Arial_Black_16);
}


// ================================================================
// RENDER DISPLAY
// ================================================================
void renderDisplay(bool force = false)
{
    uint32_t days = remainingSeconds / 86400UL;
    uint8_t hours = (remainingSeconds % 86400UL) / 3600UL;
    uint8_t mins  = (remainingSeconds % 3600UL) / 60UL;
    uint8_t secs  = remainingSeconds % 60UL;

    if (force || days != lastDays)
    {
        drawFixedDays(days);
        lastDays = days;
    }

    if (force || hours != lastHours)
    {
        drawFixedValue2(hours, X_HRS_10, X_HRS_1, HOURS_L, HOURS_R);
        lastHours = hours;
    }

    if (force || mins != lastMins)
    {
        drawFixedValue2(mins, X_MIN_10, X_MIN_1, MINS_L, MINS_R);
        lastMins = mins;
    }

    if (force || secs != lastSecs)
    {
        drawFixedValue2(secs, X_SEC_10, X_SEC_1, SECS_L, SECS_R);
        lastSecs = secs;
    }
}


// ================================================================
// BUZZER CONTROL
// ================================================================
void buzzerWrite(bool on)
{
    if (BUZZER_ACTIVE_HIGH) digitalWrite(BUZZER_PIN, on ? HIGH : LOW);
    else digitalWrite(BUZZER_PIN, on ? LOW : HIGH);
}


// ================================================================
// STOP ALARM
// ================================================================
void stopAlarm()
{
    alarmActive = false;
    alarmStartedMs = 0;
    buzzerWrite(false);
}


// ================================================================
// START ALARM
// ================================================================
void startAlarm()
{
    alarmStartedMs = millis();
    alarmActive = true;
    buzzerWrite(true);
}


// ================================================================
// SERVICE ALARM
// ================================================================
void serviceAlarm()
{
    if (!alarmActive) return;
    if ((uint32_t)(millis() - alarmStartedMs) >= ALARM_DURATION_MS) {
        stopAlarm();
    }
}


// ================================================================
// WRITE EEPROM
// ================================================================
void writePersistentData(uint8_t state, uint32_t remaining, uint32_t endTime)
{
    savedData.magic = EEPROM_MAGIC;
    savedData.version = EEPROM_VERSION;
    savedData.state = state;
    savedData.reserved = 0;
    savedData.baseSeconds = baseSeconds;
    savedData.remainingSeconds = remaining;
    savedData.finishUnix = endTime;
    EEPROM.put(0, savedData);
}


// ================================================================
// CREATE DEFAULT EEPROM STATE
// ================================================================
void createDefaultPersistentData()
{
    baseSeconds = 0UL;
    remainingSeconds = 0UL;
    running = false;
    finishUnix = 0;
    writePersistentData(TIMER_STOPPED, 0, 0);
}


// ================================================================
// LOAD EEPROM
// ================================================================
bool loadPersistentData()
{
    EEPROM.get(0, savedData);
    if (savedData.magic != EEPROM_MAGIC) return false;
    if (savedData.version != EEPROM_VERSION) return false;
    if (savedData.baseSeconds > MAX_SECONDS) return false;
    if (savedData.remainingSeconds > MAX_SECONDS) return false;

    baseSeconds = savedData.baseSeconds;
    remainingSeconds = savedData.remainingSeconds;
    finishUnix = savedData.finishUnix;
    return true;
}


// ================================================================
// RESTORE AFTER POWER LOSS
// ================================================================
void restoreCountdownFromStorage()
{
    if (!loadPersistentData()) {
        createDefaultPersistentData();
        return;
    }

    if (savedData.state == TIMER_RUNNING)
    {
        if (rtcAvailable)
        {
            uint32_t nowUnix = rtc.now().unixtime();
            if (finishUnix > nowUnix) {
                remainingSeconds = finishUnix - nowUnix;
                running = true;
                return;
            }
            // Countdown finished while power was OFF
            remainingSeconds = 0;
            running = false;
            finishUnix = 0;
            writePersistentData(TIMER_FINISHED, 0, 0);
            return;
        }
        running = false;
        remainingSeconds = savedData.remainingSeconds;
        return;
    }

    if (savedData.state == TIMER_PAUSED)
    {
        remainingSeconds = savedData.remainingSeconds;
        running = false;
        finishUnix = 0;
        return;
    }

    if (savedData.state == TIMER_FINISHED)
    {
        remainingSeconds = 0;
        running = false;
        finishUnix = 0;
        return;
    }

    // TIMER_STOPPED
    remainingSeconds = savedData.remainingSeconds;
    running = false;
    finishUnix = 0;
}


// ================================================================
// RTC COUNTDOWN SERVICE
// ================================================================
void serviceCountdown()
{
    if (!running) return;
    if ((uint32_t)(millis() - lastRtcCheckMs) < 200UL) return;

    lastRtcCheckMs = millis();
    if (!rtcAvailable) return;

    uint32_t nowUnix = rtc.now().unixtime();

    if (nowUnix >= finishUnix)
    {
        remainingSeconds = 0;
        running = false;
        finishUnix = 0;
        renderDisplay();
        writePersistentData(TIMER_FINISHED, 0, 0);
        startAlarm();
        return;
    }

    uint32_t newRemaining = finishUnix - nowUnix;
    if (newRemaining != remainingSeconds)
    {
        remainingSeconds = newRemaining;
        renderDisplay();
    }
}


// ================================================================
// START COUNTDOWN
// ================================================================
void startCountdown()
{
    stopAlarm();
    if (!rtcAvailable || remainingSeconds == 0) return;

    uint32_t nowUnix = rtc.now().unixtime();
    finishUnix = nowUnix + remainingSeconds;
    running = true;

    writePersistentData(TIMER_RUNNING, remainingSeconds, finishUnix);
}


// ================================================================
// PAUSE COUNTDOWN
// ================================================================
void pauseCountdown()
{
    if (running && rtcAvailable)
    {
        uint32_t nowUnix = rtc.now().unixtime();
        if (finishUnix > nowUnix) {
            remainingSeconds = finishUnix - nowUnix;
        } else {
            remainingSeconds = 0;
        }
    }

    running = false;
    finishUnix = 0;
    writePersistentData(TIMER_PAUSED, remainingSeconds, 0);
    renderDisplay(true);
}


// ================================================================
// RESET COUNTDOWN
// ================================================================
void resetCountdown()
{
    running = false;
    finishUnix = 0;
    remainingSeconds = baseSeconds;
    stopAlarm();
    writePersistentData(TIMER_STOPPED, remainingSeconds, 0);
    renderDisplay(true);
}


// ================================================================
// SET COUNTDOWN
// ================================================================
void setCountdown(uint32_t value)
{
    running = false;
    finishUnix = 0;
    baseSeconds = value;
    remainingSeconds = value;
    stopAlarm();
    writePersistentData(TIMER_STOPPED, remainingSeconds, 0);
    renderDisplay(true);
}


// ================================================================
// UART BUFFER & PARSING
// ================================================================
char rxLine[48];
uint8_t rxLen = 0;

bool parseSeconds(const char *text, uint32_t &value)
{
    if (!text || !*text) return false;
    char *endPtr = nullptr;
    unsigned long parsed = strtoul(text, &endPtr, 10);
    if (endPtr == text || *endPtr != '\0') return false;
    if (parsed > MAX_SECONDS) return false;

    value = (uint32_t)parsed;
    return true;
}

void processCommand(char *line)
{
    if (!line || !line[0]) return;

    if (strncmp(line, "SET,", 4) == 0) {
        uint32_t value = 0;
        if (parseSeconds(line + 4, value)) setCountdown(value);
        return;
    }
    if (strcmp(line, "START") == 0) {
        startCountdown();
        return;
    }
    if (strcmp(line, "PAUSE") == 0) {
        pauseCountdown();
        return;
    }
    if (strcmp(line, "RESET") == 0) {
        resetCountdown();
        return;
    }
}


// ================================================================
// SERIAL SERVICE
// ================================================================
void serviceSerial()
{
    while (Serial.available() > 0)
    {
        char c = (char)Serial.read();
        if (c == '\r') continue;
        if (c == '\n') {
            rxLine[rxLen] = '\0';
            processCommand(rxLine);
            rxLen = 0;
            continue;
        }
        if (rxLen < sizeof(rxLine) - 1U) {
            rxLine[rxLen++] = c;
        } else {
            rxLen = 0;
        }
    }
}


// ================================================================
// RTC SETUP
// ================================================================
void setupRTC()
{
    Wire.begin();
    if (!rtc.begin()) {
        rtcAvailable = false;
        return;
    }
    rtcAvailable = true;
    if (rtc.lostPower()) {
        rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    }
}


// ================================================================
// SETUP
// ================================================================
void setup()
{
    pinMode(BUZZER_PIN, OUTPUT);
    buzzerWrite(false);
    Serial.begin(LINK_BAUD);

    setupRTC();
    restoreCountdownFromStorage();

    dmd.begin();
    dmd.selectFont(SystemFont5x7);
    dmd.setBrightness(20);

    // Uncomment below to show startup message
    // showStartupScreen();

    drawStaticLayout();

    lastDays = 0xFFFFFFFFUL;
    lastHours = 255;
    lastMins = 255;
    lastSecs = 255;

    if (running && rtcAvailable)
    {
        uint32_t nowUnix = rtc.now().unixtime();
        if (finishUnix > nowUnix) {
            remainingSeconds = finishUnix - nowUnix;
        } else {
            remainingSeconds = 0;
            running = false;
            finishUnix = 0;
            writePersistentData(TIMER_FINISHED, 0, 0);
        }
    }

    renderDisplay(true);
}


// ================================================================
// MAIN LOOP
// ================================================================
void loop()
{
    serviceSerial();
    serviceCountdown();
    serviceAlarm();
}