#include <Arduino.h>
#include <Wire.h>
#include <EEPROM.h>
#include <RTClib.h>
#include <DMD2.h>
#include <fonts/SystemFont5x7.h>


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
static const uint8_t PANELS_HIGH = 1;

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
//
// false = active LOW
// true  = active HIGH
//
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
// DISPLAY LAYOUT
// ================================================================

static const uint8_t DAYS_L = 0;
static const uint8_t DAYS_R = 20;

static const uint8_t COLON1_X = 22;

static const uint8_t HOURS_L = 25;
static const uint8_t HOURS_R = 46;

static const uint8_t COLON2_X = 48;

static const uint8_t MINS_L = 51;
static const uint8_t MINS_R = 70;

static const uint8_t COLON3_X = 72;

static const uint8_t SECS_L = 75;
static const uint8_t SECS_R = 95;


// ================================================================
// EEPROM DATA
// ================================================================

static const uint32_t EEPROM_MAGIC = 0x49444754UL;

static const uint16_t EEPROM_VERSION = 1;


// ================================================================
// TIMER STATES
// ================================================================

enum TimerState : uint8_t
{
    TIMER_STOPPED = 0,
    TIMER_RUNNING = 1,
    TIMER_PAUSED = 2,
    TIMER_FINISHED = 3
};


// ================================================================
// EEPROM STRUCTURE
// ================================================================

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
//
// Default is ZERO.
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
// TEXT WIDTH
// ================================================================

int textWidthCompact(const char *text)
{
    int width = 0;

    while (text && *text)
    {
        width +=
            dmd.charWidth(
                *text,
                SystemFont5x7
            );

        ++text;
    }

    return width;
}


// ================================================================
// DRAW CENTERED
// ================================================================

void drawCentered(
    const char *text,
    uint8_t left,
    uint8_t right,
    int y)
{
    if (!text)
        return;


    int region =
        (int)right -
        (int)left +
        1;


    int width =
        textWidthCompact(text);


    int x = left;


    if (width < region)
    {
        x +=
            (region - width) / 2;
    }


    while (*text && x <= right)
    {
        int cw =
            dmd.charWidth(
                *text,
                SystemFont5x7
            );


        dmd.drawChar(
            x,
            y,
            *text,
            GRAPHICS_ON,
            SystemFont5x7
        );


        x += cw;

        ++text;
    }
}


// ================================================================
// STARTUP SCREEN
// ================================================================

 void showStartupScreen()
{
    dmd.clearScreen();


    drawCentered(
        "MFD BY",
        0,
        95,
        0
    );


    drawCentered(
        "INFRA DIGITECH",
        0,
        95,
        9
    );


    delay(STARTUP_DISPLAY_MS);
}


// ================================================================
// STATIC DISPLAY LAYOUT
// ================================================================

void drawStaticLayout()
{
    dmd.clearScreen();


    drawCentered(
        "Days",
        DAYS_L,
        DAYS_R,
        0
    );


    drawCentered(
        "Hrs",
        HOURS_L,
        HOURS_R,
        0
    );


    drawCentered(
        "Min",
        MINS_L,
        MINS_R,
        0
    );


    drawCentered(
        "Sec",
        SECS_L,
        SECS_R,
        0
    );


    dmd.drawChar(
        COLON1_X,
        9,
        ':',
        GRAPHICS_ON,
        SystemFont5x7
    );


    dmd.drawChar(
        COLON2_X,
        9,
        ':',
        GRAPHICS_ON,
        SystemFont5x7
    );


    dmd.drawChar(
        COLON3_X,
        9,
        ':',
        GRAPHICS_ON,
        SystemFont5x7
    );
}


// ================================================================
// CLEAR VALUE AREA
// ================================================================

void clearValueArea(
    uint8_t left,
    uint8_t right)
{
    dmd.drawFilledBox(
        left,
        8,
        right,
        15,
        GRAPHICS_OFF
    );
}


// ================================================================
// RENDER DISPLAY
// ================================================================

void renderDisplay(bool force = false)
{
    uint32_t days =
        remainingSeconds /
        86400UL;


    uint8_t hours =
        (remainingSeconds % 86400UL) /
        3600UL;


    uint8_t mins =
        (remainingSeconds % 3600UL) /
        60UL;


    uint8_t secs =
        remainingSeconds %
        60UL;


    // ============================================================
    // DAYS
    // ============================================================

    if (force || days != lastDays)
    {
        char text[6];


        snprintf(
            text,
            sizeof(text),
            "%lu",
            (unsigned long)days
        );


        clearValueArea(
            DAYS_L,
            DAYS_R
        );


        drawCentered(
            text,
            DAYS_L,
            DAYS_R,
            9
        );


        lastDays = days;
    }


    // ============================================================
    // HOURS
    // ============================================================

    if (force || hours != lastHours)
    {
        char text[3];


        snprintf(
            text,
            sizeof(text),
            "%02u",
            (unsigned int)hours
        );


        clearValueArea(
            HOURS_L,
            HOURS_R
        );


        drawCentered(
            text,
            HOURS_L,
            HOURS_R,
            9
        );


        lastHours = hours;
    }


    // ============================================================
    // MINUTES
    // ============================================================

    if (force || mins != lastMins)
    {
        char text[3];


        snprintf(
            text,
            sizeof(text),
            "%02u",
            (unsigned int)mins
        );


        clearValueArea(
            MINS_L,
            MINS_R
        );


        drawCentered(
            text,
            MINS_L,
            MINS_R,
            9
        );


        lastMins = mins;
    }


    // ============================================================
    // SECONDS
    // ============================================================

    if (force || secs != lastSecs)
    {
        char text[3];


        snprintf(
            text,
            sizeof(text),
            "%02u",
            (unsigned int)secs
        );


        clearValueArea(
            SECS_L,
            SECS_R
        );


        drawCentered(
            text,
            SECS_L,
            SECS_R,
            9
        );


        lastSecs = secs;
    }
}


// ================================================================
// BUZZER CONTROL
// ================================================================

void buzzerWrite(bool on)
{
    if (BUZZER_ACTIVE_HIGH)
    {
        digitalWrite(
            BUZZER_PIN,
            on ? HIGH : LOW
        );
    }
    else
    {
        digitalWrite(
            BUZZER_PIN,
            on ? LOW : HIGH
        );
    }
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
    alarmStartedMs =
        millis();


    alarmActive = true;


    buzzerWrite(true);
}


// ================================================================
// SERVICE ALARM
// ================================================================

void serviceAlarm()
{
    if (!alarmActive)
        return;


    if ((uint32_t)(
            millis() -
            alarmStartedMs
        ) >= ALARM_DURATION_MS)
    {
        stopAlarm();
    }
}


// ================================================================
// WRITE EEPROM
// ================================================================

void writePersistentData(
    uint8_t state,
    uint32_t remaining,
    uint32_t endTime)
{
    savedData.magic =
        EEPROM_MAGIC;


    savedData.version =
        EEPROM_VERSION;


    savedData.state =
        state;


    savedData.reserved =
        0;


    savedData.baseSeconds =
        baseSeconds;


    savedData.remainingSeconds =
        remaining;


    savedData.finishUnix =
        endTime;


    EEPROM.put(
        0,
        savedData
    );
}


// ================================================================
// CREATE DEFAULT EEPROM STATE
// ================================================================
//
// IMPORTANT:
//
// Default countdown = ZERO.
// ================================================================

void createDefaultPersistentData()
{
    baseSeconds = 0UL;

    remainingSeconds = 0UL;

    running = false;

    finishUnix = 0;


    writePersistentData(
        TIMER_STOPPED,
        0,
        0
    );
}


// ================================================================
// LOAD EEPROM
// ================================================================

bool loadPersistentData()
{
    EEPROM.get(
        0,
        savedData
    );


    if (savedData.magic != EEPROM_MAGIC)
    {
        return false;
    }


    if (savedData.version != EEPROM_VERSION)
    {
        return false;
    }


    // Zero is now a valid base value.
    if (savedData.baseSeconds >
        MAX_SECONDS)
    {
        return false;
    }


    if (savedData.remainingSeconds >
        MAX_SECONDS)
    {
        return false;
    }


    baseSeconds =
        savedData.baseSeconds;


    remainingSeconds =
        savedData.remainingSeconds;


    finishUnix =
        savedData.finishUnix;


    return true;
}


// ================================================================
// RESTORE AFTER POWER LOSS
// ================================================================

void restoreCountdownFromStorage()
{
    if (!loadPersistentData())
    {
        createDefaultPersistentData();

        return;
    }


    // ============================================================
    // TIMER WAS RUNNING BEFORE POWER LOSS
    // ============================================================

    if (savedData.state ==
        TIMER_RUNNING)
    {
        if (rtcAvailable)
        {
            uint32_t nowUnix =
                rtc.now().unixtime();


            // ----------------------------------------------------
            // Still running
            // ----------------------------------------------------

            if (finishUnix >
                nowUnix)
            {
                remainingSeconds =
                    finishUnix -
                    nowUnix;


                running = true;


                return;
            }


            // ----------------------------------------------------
            // Countdown finished while power was OFF
            // ----------------------------------------------------

            remainingSeconds = 0;

            running = false;

            finishUnix = 0;


            writePersistentData(
                TIMER_FINISHED,
                0,
                0
            );


            return;
        }


        // RTC not available.
        // Use last known value but don't run.
        running = false;


        remainingSeconds =
            savedData.remainingSeconds;


        return;
    }


    // ============================================================
    // PAUSED
    // ============================================================

    if (savedData.state ==
        TIMER_PAUSED)
    {
        remainingSeconds =
            savedData.remainingSeconds;


        running = false;

        finishUnix = 0;


        return;
    }


    // ============================================================
    // FINISHED
    // ============================================================

    if (savedData.state ==
        TIMER_FINISHED)
    {
        remainingSeconds = 0;

        running = false;

        finishUnix = 0;


        return;
    }


    // ============================================================
    // STOPPED
    // ============================================================

    remainingSeconds =
        savedData.remainingSeconds;


    running = false;

    finishUnix = 0;
}


// ================================================================
// RTC COUNTDOWN SERVICE
// ================================================================

void serviceCountdown()
{
    if (!running)
        return;


    // Check RTC 5 times/second.
    if ((uint32_t)(
            millis() -
            lastRtcCheckMs
        ) < 200UL)
    {
        return;
    }


    lastRtcCheckMs =
        millis();


    if (!rtcAvailable)
        return;


    uint32_t nowUnix =
        rtc.now().unixtime();


    // ============================================================
    // FINISHED
    // ============================================================

    if (nowUnix >= finishUnix)
    {
        remainingSeconds = 0;

        running = false;

        finishUnix = 0;


        renderDisplay();


        writePersistentData(
            TIMER_FINISHED,
            0,
            0
        );


        startAlarm();


        return;
    }


    // ============================================================
    // ACTIVE
    // ============================================================

    uint32_t newRemaining =
        finishUnix -
        nowUnix;


    if (newRemaining !=
        remainingSeconds)
    {
        remainingSeconds =
            newRemaining;


        renderDisplay();
    }
}


// ================================================================
// START COUNTDOWN
// ================================================================

void startCountdown()
{
    stopAlarm();


    if (!rtcAvailable)
    {
        return;
    }


    // If timer is zero, there is nothing to start.
    if (remainingSeconds == 0)
    {
        return;
    }


    uint32_t nowUnix =
        rtc.now().unixtime();


    finishUnix =
        nowUnix +
        remainingSeconds;


    running = true;


    writePersistentData(
        TIMER_RUNNING,
        remainingSeconds,
        finishUnix
    );
}


// ================================================================
// PAUSE COUNTDOWN
// ================================================================

void pauseCountdown()
{
    if (running &&
        rtcAvailable)
    {
        uint32_t nowUnix =
            rtc.now().unixtime();


        if (finishUnix >
            nowUnix)
        {
            remainingSeconds =
                finishUnix -
                nowUnix;
        }
        else
        {
            remainingSeconds = 0;
        }
    }


    running = false;

    finishUnix = 0;


    writePersistentData(
        TIMER_PAUSED,
        remainingSeconds,
        0
    );


    renderDisplay(true);
}


// ================================================================
// RESET COUNTDOWN
// ================================================================
//
// RESET returns to last SET value.
//
// If no SET has ever been received:
// RESET returns to ZERO.
// ================================================================

void resetCountdown()
{
    running = false;

    finishUnix = 0;


    remainingSeconds =
        baseSeconds;


    stopAlarm();


    writePersistentData(
        TIMER_STOPPED,
        remainingSeconds,
        0
    );


    renderDisplay(true);
}


// ================================================================
// SET COUNTDOWN
// ================================================================

void setCountdown(uint32_t value)
{
    running = false;

    finishUnix = 0;


    baseSeconds =
        value;


    remainingSeconds =
        value;


    stopAlarm();


    writePersistentData(
        TIMER_STOPPED,
        remainingSeconds,
        0
    );


    renderDisplay(true);
}


// ================================================================
// UART BUFFER
// ================================================================

char rxLine[48];

uint8_t rxLen = 0;


// ================================================================
// PARSE SECONDS
// ================================================================

bool parseSeconds(
    const char *text,
    uint32_t &value)
{
    if (!text ||
        !*text)
    {
        return false;
    }


    char *endPtr =
        nullptr;


    unsigned long parsed =
        strtoul(
            text,
            &endPtr,
            10
        );


    if (endPtr == text)
        return false;


    if (*endPtr != '\0')
        return false;


    // SET,0 is allowed.
    if (parsed >
        MAX_SECONDS)
    {
        return false;
    }


    value =
        (uint32_t)parsed;


    return true;
}


// ================================================================
// PROCESS UART COMMAND
// ================================================================

void processCommand(char *line)
{
    if (!line ||
        !line[0])
    {
        return;
    }


    // ============================================================
    // SET
    //
    // Examples:
    //
    // SET,300
    // SET,60
    // SET,0
    // ============================================================

    if (strncmp(
            line,
            "SET,",
            4
        ) == 0)
    {
        uint32_t value = 0;


        if (parseSeconds(
                line + 4,
                value
            ))
        {
            setCountdown(value);
        }


        return;
    }


    // ============================================================
    // START
    // ============================================================

    if (strcmp(
            line,
            "START"
        ) == 0)
    {
        startCountdown();

        return;
    }


    // ============================================================
    // PAUSE
    // ============================================================

    if (strcmp(
            line,
            "PAUSE"
        ) == 0)
    {
        pauseCountdown();

        return;
    }


    // ============================================================
    // RESET
    // ============================================================

    if (strcmp(
            line,
            "RESET"
        ) == 0)
    {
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
        char c =
            (char)Serial.read();


        if (c == '\r')
        {
            continue;
        }


        if (c == '\n')
        {
            rxLine[rxLen] =
                '\0';


            processCommand(
                rxLine
            );


            rxLen = 0;


            continue;
        }


        if (rxLen <
            sizeof(rxLine) - 1U)
        {
            rxLine[rxLen++] =
                c;
        }
        else
        {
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


    if (!rtc.begin())
    {
        rtcAvailable = false;

        return;
    }


    rtcAvailable = true;


    // ------------------------------------------------------------
    // If RTC backup battery was removed/dead,
    // initialize it to sketch compile date/time.
    // ------------------------------------------------------------

    if (rtc.lostPower())
    {
        rtc.adjust(
            DateTime(
                F(__DATE__),
                F(__TIME__)
            )
        );
    }
}


// ================================================================
// SETUP
// ================================================================

void setup()
{
    // ============================================================
    // BUZZER
    // ============================================================

    pinMode(
        BUZZER_PIN,
        OUTPUT
    );


    buzzerWrite(false);


    // ============================================================
    // UART
    // ============================================================

    Serial.begin(
        LINK_BAUD
    );


    // ============================================================
    // RTC
    // ============================================================

    setupRTC();


    // ============================================================
    // RESTORE EEPROM/RTC TIMER STATE
    // ============================================================

    restoreCountdownFromStorage();


    // ============================================================
    // DMD
    // ============================================================

    dmd.begin();


    dmd.selectFont(
        SystemFont5x7
    );


    // Keep the brightness setting that worked smoothly.
    dmd.setBrightness(40);


    // ============================================================
    // STARTUP MESSAGE
    // ============================================================

    showStartupScreen();


    // ============================================================
    // DRAW CLOCK
    // ============================================================

    drawStaticLayout();


    lastDays =
        0xFFFFFFFFUL;


    lastHours = 255;
    lastMins = 255;
    lastSecs = 255;


    // ============================================================
    // ACCOUNT FOR THE 3-SECOND STARTUP MESSAGE
    // ============================================================

    if (running &&
        rtcAvailable)
    {
        uint32_t nowUnix =
            rtc.now().unixtime();


        if (finishUnix >
            nowUnix)
        {
            remainingSeconds =
                finishUnix -
                nowUnix;
        }
        else
        {
            remainingSeconds = 0;

            running = false;

            finishUnix = 0;


            writePersistentData(
                TIMER_FINISHED,
                0,
                0
            );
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