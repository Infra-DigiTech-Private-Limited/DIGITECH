#include <SPI.h>
#include <LoRa.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define LCD_COLS 16   // set 16 for 16x2 LCD; use 20 if your LCD is 20x4
#define LCD_ROWS 2    // set 2 for 16x2 LCD; use 4 if your LCD is 20x4

LiquidCrystal_I2C lcd(0x27, LCD_COLS, LCD_ROWS);

#define SS 10
#define RST 9
#define DIO0 2

#define LED_PIN A1
#define LED A0
#define LED1 A3
#define BUTTON_PIN 6
#define MASTER_RESET_PIN 8

#define MESSAGE_SWITCH_DELAY 3000   // delay between queued messages
#define RESET_BANNER_DELAY 1500     // how long to show reset confirmation
#define SCROLL_DELAY 350
#define MAX_QUEUE 20

String messageQueue[MAX_QUEUE];
int front = 0;
int rear = 0;
int queueCount = 0;

bool lastButtonState = HIGH;
bool blinkState = false;

unsigned long lastBlinkTime = 0;
unsigned long lastMessageSwitch = 0;
unsigned long lastScrollUpdate = 0;

int displayMessage = 0;
int scrollOffset = 0;

// Non-blocking receive indicator blink on LED1
int receiveBlinkCount = 0;
bool receiveBlinkState = false;
unsigned long lastReceiveBlinkTime = 0;

// Master reset debounce and temporary LCD banner
bool resetWasPressed = false;
unsigned long resetPressedTime = 0;
const unsigned long RESET_DEBOUNCE_MS = 50;
bool resetBannerActive = false;
unsigned long resetBannerStarted = 0;

void setup() {
  Serial.begin(9600);

  lcd.init();
  lcd.backlight();
  lcd.clear();
delay(1500);
  lcd.setCursor(0, 0);
  lcd.print("Panic System");
  lcd.setCursor(0, 1);
  lcd.print("Mfd by DigiTech");
delay(2000);
  pinMode(LED1, OUTPUT);
  pinMode(LED, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(MASTER_RESET_PIN, INPUT_PULLUP);  // Button must connect pin 8 to GND when pressed

  digitalWrite(LED1, LOW);
  digitalWrite(LED, LOW);
  digitalWrite(LED_PIN, LOW);

  LoRa.setPins(SS, RST, DIO0);

  if (!LoRa.begin(433E6)) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("System Failure!");
    while (1);
  }

  LoRa.setSyncWord(0xF3);
  LoRa.setSpreadingFactor(12);
  LoRa.setSignalBandwidth(125E3);
  LoRa.setCodingRate4(8);
  LoRa.setPreambleLength(12);
  LoRa.enableCrc();

  LoRa.receive();
delay(1000);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("System Starting.");
  delay(3500);
  updateLCD();
}

void loop() {
  receiveLoRaMessage();
  handleButton();
  handleMasterReset();
  handleAlarmBlink();
  handleReceiveBlink();
  handleResetBannerTimeout();
  rotateLCDQueue();
}

void receiveLoRaMessage() {
  int packetSize = LoRa.parsePacket();

  if (packetSize) {
    String receivedText = "";

    while (LoRa.available()) {
      receivedText += (char)LoRa.read();
    }

    receivedText.trim();
    Serial.print("LoRa received: ");
    Serial.println(receivedText);

    // Use this filter only if transmitter sends messages starting with PANIC:
    if (!receivedText.startsWith("PANIC:")) {
      LoRa.receive();
      return;
    }

    if (messageAlreadyInQueue(receivedText)) {
      LoRa.receive();
      return;
    }

    if (queueCount < MAX_QUEUE) {
      bool wasEmpty = (queueCount == 0);

      messageQueue[rear] = receivedText;
      rear = (rear + 1) % MAX_QUEUE;
      queueCount++;

      resetBannerActive = false;
      startReceiveBlink();

      // Start showing from the oldest queued message when a new alarm sequence begins.
      // If messages are already displayed, keep the current position so the queue order is not restarted.
      if (wasEmpty) {
        resetLCDScroll();
        updateLCD();
      }
    } else {
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("EMERGENCY!");
    }

    LoRa.receive();
  }
}

bool messageAlreadyInQueue(String msg) {
  for (int i = 0; i < queueCount; i++) {
    int index = (front + i) % MAX_QUEUE;
    if (messageQueue[index] == msg) {
      return true;
    }
  }
  return false;
}

void startReceiveBlink() {
  receiveBlinkCount = 4;   // 4 edges = two flashes
  receiveBlinkState = false;
  lastReceiveBlinkTime = 0;
}

void handleReceiveBlink() {
  if (receiveBlinkCount <= 0) {
    digitalWrite(LED1, LOW);
    return;
  }

  if (millis() - lastReceiveBlinkTime >= 200) {
    lastReceiveBlinkTime = millis();
    receiveBlinkState = !receiveBlinkState;
    digitalWrite(LED1, receiveBlinkState);
    receiveBlinkCount--;
  }
}

void clearPanicQueue() {
  for (int i = 0; i < MAX_QUEUE; i++) {
    messageQueue[i] = "";
  }

  front = 0;
  rear = 0;
  queueCount = 0;
  resetLCDScroll();

  digitalWrite(LED, LOW);
  digitalWrite(LED_PIN, LOW);
  digitalWrite(LED1, LOW);
  blinkState = false;
  receiveBlinkCount = 0;
  
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("MASTER RESET");
  lcd.setCursor(0, 1);
  lcd.print("All cleared");
  delay(1000);
  resetBannerActive = true;
  resetBannerStarted = millis();
  Serial.println("Master reset done");

  LoRa.receive();
}

void handleResetBannerTimeout() {
  if (resetBannerActive && (millis() - resetBannerStarted >= RESET_BANNER_DELAY)) {
    resetBannerActive = false;
    updateLCD();   // return to initial normal display after reset confirmation
  }
}

void handleMasterReset() {
  bool resetReading = digitalRead(MASTER_RESET_PIN);

  if (resetReading == LOW && !resetWasPressed) {
    if (resetPressedTime == 0) {
      resetPressedTime = millis();
    }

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

String getWindowText(String text, int width) {
  if (text.length() <= width) {
    while (text.length() < width) {
      text += " ";
    }
    return text;
  }

  String paddedText = text + "   ";
  int maxOffset = paddedText.length();
  int start = scrollOffset % maxOffset;
  String doubledText = paddedText + paddedText;
  return doubledText.substring(start, start + width);
}

void handleAlarmBlink() {
  if (queueCount > 0) {
    if (millis() - lastBlinkTime >= 500) {
      lastBlinkTime = millis();
      blinkState = !blinkState;

      digitalWrite(LED, blinkState);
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
      messageQueue[front] = "";
      front = (front + 1) % MAX_QUEUE;
      queueCount--;

      resetLCDScroll();
      updateLCD();

      if (queueCount == 0) {
        digitalWrite(LED, LOW);
        digitalWrite(LED_PIN, LOW);
      }
    }
  }

  lastButtonState = currentButtonState;
}

void updateLCD() {
  lcd.clear();

  if (queueCount == 0) {
    lcd.setCursor(0, 0);
    lcd.print(getWindowText("No Panic Calls", LCD_COLS));
    lcd.setCursor(0, 1);
    lcd.print(getWindowText("System Normal", LCD_COLS));

#if LCD_ROWS >= 4
    lcd.setCursor(0, 3);
    lcd.print(getWindowText("B6 Ack P8 Reset", LCD_COLS));
#endif
    return;
  }

  if (displayMessage >= queueCount) {
    displayMessage = 0;
  }

  int index = (front + displayMessage) % MAX_QUEUE;
  String msg = messageQueue[index];

  // Remove the PANIC: prefix so the useful LoRa message is visible first.
  if (msg.startsWith("PANIC:")) {
    msg = msg.substring(6);
    msg.trim();
  }

  // IMPORTANT:
  // The previous version printed the actual message on LCD row 2.
  // On a 16x2 display, row 2 is invisible, so the LCD only showed "Showing 1 of 1".
  // This version always prints the LoRa message on the first visible row.
  lcd.setCursor(0, 0);
  lcd.print(getWindowText(msg, LCD_COLS));

  lcd.setCursor(0, 1);
  String status = "Total Calls " + String(queueCount);
  lcd.print(getWindowText(status, LCD_COLS));

#if LCD_ROWS >= 4
  lcd.setCursor(0, 2);
  lcd.print(getWindowText("Total Calls: " + String(queueCount), LCD_COLS));

  lcd.setCursor(0, 3);
  lcd.print(getWindowText("B6 Ack P8 Reset", LCD_COLS));
#endif
}

void rotateLCDQueue() {
  if (queueCount == 0 || resetBannerActive) return;

  int index = (front + displayMessage) % MAX_QUEUE;
  String msg = messageQueue[index];
  if (msg.startsWith("PANIC:")) {
    msg = msg.substring(6);
    msg.trim();
  }

  if (msg.length() > LCD_COLS && millis() - lastScrollUpdate >= SCROLL_DELAY) {
    lastScrollUpdate = millis();
    scrollOffset++;
    updateLCD();
  }

  if (queueCount > 1 && millis() - lastMessageSwitch >= MESSAGE_SWITCH_DELAY) {
    lastMessageSwitch = millis();
    displayMessage++;

    if (displayMessage >= queueCount) {
      displayMessage = 0;
    }

    scrollOffset = 0;
    updateLCD();
  }
}
