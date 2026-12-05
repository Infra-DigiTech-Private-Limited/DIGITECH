// working panic alaram reciever.
#include <SPI.h>
#include <LoRa.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define LCD_COLS 20
#define LCD_ROWS 4
LiquidCrystal_I2C lcd(0x27, LCD_COLS, LCD_ROWS);

#define SS 10
#define RST 9
#define DIO0 2

#define LED_PIN A1
#define LED A0
#define LED1 A3
#define BUTTON_PIN 6
#define MASTER_RESET_PIN 8

#define MESSAGE_SWITCH_DELAY 3000UL
#define RESET_BANNER_DELAY 1500UL
#define SCROLL_DELAY 350UL
#define DEVICE_STATUS_REFRESH_MS 1000UL

#define MAX_QUEUE 15
#define MAX_DEVICES 20
#define NAME_LEN 13          
#define RX_BUF_LEN 40

#define DEVICE_TIMEOUT_MS 180000UL  
#define DEVICE_GRACE_MS 45000UL        

char panicQueue[MAX_QUEUE][NAME_LEN];
int front = 0;
int rear = 0;
int queueCount = 0;

char deviceNames[MAX_DEVICES][NAME_LEN];
unsigned long deviceLastSeen[MAX_DEVICES];
unsigned long deviceFirstSeen[MAX_DEVICES];
int deviceCount = 0;

bool loraOK = false;
bool lastButtonState = HIGH;
bool blinkState = false;

unsigned long lastBlinkTime = 0;
unsigned long lastMessageSwitch = 0;
unsigned long lastScrollUpdate = 0;
unsigned long lastDeviceStatusRefresh = 0;
unsigned long lastLoRaRetry = 0;

int displayMessage = 0;
int scrollOffset = 0;

int receiveBlinkCount = 0;
bool receiveBlinkState = false;
unsigned long lastReceiveBlinkTime = 0;

bool resetWasPressed = false;
unsigned long resetPressedTime = 0;
const unsigned long RESET_DEBOUNCE_MS = 50UL;
bool resetBannerActive = false;
unsigned long resetBannerStarted = 0;

char lastShownLine0[LCD_COLS + 1] = "";
char lastShownLine1[LCD_COLS + 1] = "";
char lastShownLine2[LCD_COLS + 1] = "";
char lastShownLine3[LCD_COLS + 1] = "";

void setup() {
  Serial.begin(9600);

  lcd.init();
  lcd.backlight();
  lcd.clear();
  delay(250);
  lcd.setCursor(0, 0); lcd.print("Panic Alarm System");
  lcd.setCursor(0, 1); lcd.print("Mfd by DIGITECH");
  lcd.setCursor(0, 2); lcd.print("Starting System");
  lcd.setCursor(0, 3); lcd.print("Please wait...");
 delay(4000);
  pinMode(LED1, OUTPUT);
  pinMode(LED, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(MASTER_RESET_PIN, INPUT_PULLUP);

  digitalWrite(LED1, LOW);
  digitalWrite(LED, LOW);
  digitalWrite(LED_PIN, LOW);

  LoRa.setPins(SS, RST, DIO0);
  loraOK = initLoRa();

  delay(800);
  forceLCDRefresh();
}

void loop() {
  if (!loraOK) {
    retryLoRaIfNeeded();
    handleMasterReset();
    return;
  }

  receiveLoRaMessage();
  handleButton();
  handleMasterReset();
  handleAlarmBlink();
  handleReceiveBlink();
  handleResetBannerTimeout();
  rotateLCDQueue();
  refreshDeviceStatus();
}

bool initLoRa() {
  if (!LoRa.begin(433E6)) {
    showLoRaError();
    return false;
  }

  LoRa.setSyncWord(0xF3);
  LoRa.setSpreadingFactor(12);
  LoRa.setSignalBandwidth(125E3);
  LoRa.setCodingRate4(8);
  LoRa.setPreambleLength(12);
  LoRa.enableCrc();
  LoRa.receive();

  Serial.println("LoRa receiver ready");
  return true;
}

void showLoRaError() {
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("System Starting Failed");
  lcd.setCursor(0, 1); lcd.print("For Service Call");
  lcd.setCursor(0, 2); lcd.print("+919844120216");
}

void retryLoRaIfNeeded() {
  if (millis() - lastLoRaRetry < 3000UL) return;
  lastLoRaRetry = millis();
  loraOK = initLoRa();
  if (loraOK) forceLCDRefresh();
}

void receiveLoRaMessage() {
  int packetSize = LoRa.parsePacket();
  if (!packetSize) return;

  char rx[RX_BUF_LEN];
  byte len = 0;

  while (LoRa.available() && len < RX_BUF_LEN - 1) {
    char c = (char)LoRa.read();
    if (c >= 32 && c <= 126) rx[len++] = c;
  }
  rx[len] = '\0';
  trimUpper(rx);

  Serial.print("LoRa received: ");
  Serial.println(rx);

  if (startsWith(rx, "PANIC:")) {
    char name[NAME_LEN];
    extractName(rx + 6, name);
    if (name[0] != '\0') {
      updateDeviceSeen(name);
      startReceiveBlink();
      if (!messageAlreadyInQueue(name)) addPanicMessage(name);
      else updateLCD();
    }
  } else if (startsWith(rx, "HEARTBEAT:")) {
    char name[NAME_LEN];
    extractName(rx + 10, name);
    if (name[0] != '\0') {
      updateDeviceSeen(name);
      startReceiveBlink();
      updateLCD();
    }
  } else if (startsWith(rx, "ONLINE:")) {
    char name[NAME_LEN];
    extractName(rx + 7, name);
    if (name[0] != '\0') {
      updateDeviceSeen(name);
      startReceiveBlink();
      updateLCD();
    }
  }

  LoRa.receive();
}

bool startsWith(const char *text, const char *prefix) {
  while (*prefix) {
    if (*text++ != *prefix++) return false;
  }
  return true;
}

void extractName(const char *src, char *dest) {
  byte j = 0;
  while (*src == ' ') src++;

  while (*src && *src != '|' && j < NAME_LEN - 1) {
    char c = *src++;
    if (c >= 'a' && c <= 'z') c -= 32;
    if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_') {
      dest[j++] = c;
    }
  }
  dest[j] = '\0';
}

void trimUpper(char *text) {
  int start = 0;
  while (text[start] == ' ') start++;

  int end = strlen(text) - 1;
  while (end >= start && text[end] == ' ') end--;

  int j = 0;
  for (int i = start; i <= end; i++) {
    char c = text[i];
    if (c >= 'a' && c <= 'z') c -= 32;
    text[j++] = c;
  }
  text[j] = '\0';
}

void addPanicMessage(const char *deviceName) {
  if (queueCount >= MAX_QUEUE) {
    lcd.clear();
    lcd.setCursor(0, 0); lcd.print("EMERGENCY");
    lcd.setCursor(0, 1); lcd.print("Press Master Reset");
    return;
  }

  bool wasEmpty = (queueCount == 0);
  strncpy(panicQueue[rear], deviceName, NAME_LEN - 1);
  panicQueue[rear][NAME_LEN - 1] = '\0';
  rear = (rear + 1) % MAX_QUEUE;
  queueCount++;

  resetBannerActive = false;
  if (wasEmpty) resetLCDScroll();
  updateLCD();
}

int findDeviceIndex(const char *deviceName) {
  for (int i = 0; i < deviceCount; i++) {
    if (strcmp(deviceNames[i], deviceName) == 0) return i;
  }
  return -1;
}

void updateDeviceSeen(const char *deviceName) {
  if (deviceName[0] == '\0') return;

  int index = findDeviceIndex(deviceName);
  if (index >= 0) {
    deviceLastSeen[index] = millis();
    return;
  }

  if (deviceCount < MAX_DEVICES) {
    strncpy(deviceNames[deviceCount], deviceName, NAME_LEN - 1);
    deviceNames[deviceCount][NAME_LEN - 1] = '\0';
    deviceLastSeen[deviceCount] = millis();
    deviceFirstSeen[deviceCount] = millis();
    deviceCount++;
  }
}

bool isDeviceActive(int index) {
  return (millis() - deviceLastSeen[index]) <= DEVICE_TIMEOUT_MS;
}

bool isDevicePastGrace(int index) {
  return (millis() - deviceFirstSeen[index]) >= DEVICE_GRACE_MS;
}

int getActiveDeviceCount() {
  int activeCount = 0;
  for (int i = 0; i < deviceCount; i++) {
    if (isDeviceActive(i)) activeCount++;
  }
  return activeCount;
}

void makeDeviceErrorLine(char *out) {
  for (int i = 0; i < deviceCount; i++) {
    if (!isDeviceActive(i) && isDevicePastGrace(i)) {
      snprintf(out, LCD_COLS + 1, "ERROR:%s FAIL", deviceNames[i]);
      return;
    }
  }
  strncpy(out, "System Active", LCD_COLS);
  out[LCD_COLS] = '\0';
}

void refreshDeviceStatus() {
  if (resetBannerActive) return;
  if (millis() - lastDeviceStatusRefresh < DEVICE_STATUS_REFRESH_MS) return;
  lastDeviceStatusRefresh = millis();
  updateLCD();
}

bool messageAlreadyInQueue(const char *name) {
  for (int i = 0; i < queueCount; i++) {
    int index = (front + i) % MAX_QUEUE;
    if (strcmp(panicQueue[index], name) == 0) return true;
  }
  return false;
}

void startReceiveBlink() {
  receiveBlinkCount = 4;
  receiveBlinkState = false;
  lastReceiveBlinkTime = 0;
}

void handleReceiveBlink() {
  if (receiveBlinkCount <= 0) {
    digitalWrite(LED1, LOW);
    return;
  }
  if (millis() - lastReceiveBlinkTime >= 200UL) {
    lastReceiveBlinkTime = millis();
    receiveBlinkState = !receiveBlinkState;
    digitalWrite(LED1, receiveBlinkState ? HIGH : LOW);
    receiveBlinkCount--;
  }
}

void clearPanicQueue() {
  for (int i = 0; i < MAX_QUEUE; i++) panicQueue[i][0] = '\0';
  front = 0;
  rear = 0;
  queueCount = 0;
  resetLCDScroll();

  digitalWrite(LED, LOW);
  digitalWrite(LED_PIN, LOW);
  digitalWrite(LED1, LOW);
  blinkState = false;
  receiveBlinkCount = 0;

  char line2[LCD_COLS + 1];
  char line3[LCD_COLS + 1];
  snprintf(line2, sizeof(line2), "Connected Floors: %d", getActiveDeviceCount());
  makeDeviceErrorLine(line3);

  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("MASTER RESET");
  lcd.setCursor(0, 1); lcd.print("All Calls Cleared");
  lcd.setCursor(0, 2); lcd.print(padTemp(line2));
  lcd.setCursor(0, 3); lcd.print(padTemp(line3));

  resetBannerActive = true;
  resetBannerStarted = millis();
  if (loraOK) LoRa.receive();
}

void handleResetBannerTimeout() {
  if (resetBannerActive && (millis() - resetBannerStarted >= RESET_BANNER_DELAY)) {
    resetBannerActive = false;
    forceLCDRefresh();
  }
}

void handleMasterReset() {
  bool resetReading = digitalRead(MASTER_RESET_PIN);
  if (resetReading == LOW && !resetWasPressed) {
    if (resetPressedTime == 0) resetPressedTime = millis();
    if (millis() - resetPressedTime >= RESET_DEBOUNCE_MS) {
      clearPanicQueue();
      resetWasPressed = true;
      resetPressedTime = 0;
    }
  }
  if (resetReading == HIGH) {
    resetWasPressed = false;
    resetPressedTime = 0;
  }
}

void resetLCDScroll() {
  displayMessage = 0;
  scrollOffset = 0;
  lastMessageSwitch = millis();
  lastScrollUpdate = millis();
}

char *padTemp(char *text) {
  static char line[LCD_COLS + 1];
  byte i = 0;
  while (text[i] && i < LCD_COLS) {
    line[i] = text[i];
    i++;
  }
  while (i < LCD_COLS) line[i++] = ' ';
  line[LCD_COLS] = '\0';
  return line;
}

void makeWindowText(const char *text, char *out) {
  int len = strlen(text);
  if (len <= LCD_COLS) {
    byte i = 0;
    while (text[i] && i < LCD_COLS) {
      out[i] = text[i];
      i++;
    }
    while (i < LCD_COLS) out[i++] = ' ';
    out[LCD_COLS] = '\0';
    return;
  }

  int cycleLen = len + 3;
  int start = scrollOffset % cycleLen;
  for (int i = 0; i < LCD_COLS; i++) {
    int pos = (start + i) % cycleLen;
    out[i] = (pos < len) ? text[pos] : ' ';
  }
  out[LCD_COLS] = '\0';
}

void handleAlarmBlink() {
  if (queueCount > 0) {
    if (millis() - lastBlinkTime >= 500UL) {
      lastBlinkTime = millis();
      blinkState = !blinkState;
      digitalWrite(LED, blinkState ? HIGH : LOW);
      digitalWrite(LED_PIN, HIGH);
    }
  } else {
    digitalWrite(LED, LOW);
    digitalWrite(LED_PIN, LOW);
    blinkState = false;
  }
}

void handleButton() {
  bool currentButtonState = digitalRead(BUTTON_PIN);
  if (lastButtonState == HIGH && currentButtonState == LOW) {
    if (queueCount > 0) {
      panicQueue[front][0] = '\0';
      front = (front + 1) % MAX_QUEUE;
      queueCount--;
      resetLCDScroll();
      forceLCDRefresh();
    }
  }
  lastButtonState = currentButtonState;
}

void forceLCDRefresh() {
  lastShownLine0[0] = '\0';
  lastShownLine1[0] = '\0';
  lastShownLine2[0] = '\0';
  lastShownLine3[0] = '\0';
  updateLCD();
}

void printLineIfChanged(byte row, char *text, char *lastText) {
  padTemp(text);
  char padded[LCD_COLS + 1];
  strncpy(padded, padTemp(text), LCD_COLS + 1);
  if (strcmp(padded, lastText) != 0) {
    lcd.setCursor(0, row);
    lcd.print(padded);
    strncpy(lastText, padded, LCD_COLS + 1);
  }
}

void updateLCD() {
  if (resetBannerActive) return;

  char line0[LCD_COLS + 1];
  char line1[LCD_COLS + 1];
  char line2[LCD_COLS + 1];
  char line3[LCD_COLS + 1];
  char temp[32];

  snprintf(line2, sizeof(line2), "Connected Floors: %d", getActiveDeviceCount());
  makeDeviceErrorLine(line3);

  if (queueCount == 0) {
    makeWindowText("No Calls", line0);
    makeWindowText("Controller Active", line1);
  } else {
    if (displayMessage >= queueCount) displayMessage = 0;
    int index = (front + displayMessage) % MAX_QUEUE;
    snprintf(temp, sizeof(temp), "PANIC: %s", panicQueue[index]);
    makeWindowText(temp, line0);
    snprintf(line1, sizeof(line1), "Total Calls %d",  queueCount);
  }

  printLineIfChanged(0, line0, lastShownLine0);
  printLineIfChanged(1, line1, lastShownLine1);
  printLineIfChanged(2, line2, lastShownLine2);
  printLineIfChanged(3, line3, lastShownLine3);
}

void rotateLCDQueue() {
  if (queueCount == 0 || resetBannerActive) return;

  int index = (front + displayMessage) % MAX_QUEUE;
  int msgLen = 7 + strlen(panicQueue[index]);

  if (msgLen > LCD_COLS && millis() - lastScrollUpdate >= SCROLL_DELAY) {
    lastScrollUpdate = millis();
    scrollOffset++;
    updateLCD();
  }

  if (queueCount > 1 && millis() - lastMessageSwitch >= MESSAGE_SWITCH_DELAY) {
    lastMessageSwitch = millis();
    displayMessage++;
    if (displayMessage >= queueCount) displayMessage = 0;
    scrollOffset = 0;
    forceLCDRefresh();
  }
}
