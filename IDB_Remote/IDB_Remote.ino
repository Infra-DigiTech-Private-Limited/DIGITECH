#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

const char* AP_SSID = "IDB-Web-Control";//Change this for SSID name

const char* AP_PASSWORD = "12345678";//Change this for password

const uint32_t CONTROLLER_BAUD = 2400;

ESP8266WebServer server(80);

const uint8_t MAX_COLUMN_INDEX = 2; // Last column index (columns from 0 to 2)

const uint8_t MAX_LINE_INDEX_BY_COLUMN[MAX_COLUMN_INDEX + 1] = {
  22, // Column 0: lines 0 to 22
  22, // Column 1: lines 0 to 22
  22  // Column 2: lines 0 to 22
};

bool editMode = false;
bool numberEntered = false;

uint8_t currentColumn = 0;
uint8_t currentLine = 0;

uint8_t digits[4] = {
  0x0F,
  0x0F,
  0x0F,
  0x0F
};


uint8_t digitFlags = 0x0F;

const char PAGE[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang="en">

<head>
  <meta charset="UTF-8">

  <meta
    name="viewport"
    content="width=device-width, initial-scale=1.0, user-scalable=no"
  >

  <title>IDB Display Settings</title>

  <style>
    * {
      box-sizing: border-box;
      -webkit-tap-highlight-color: transparent;
    }

    body {
      margin: 0;
      min-height: 100vh;
      padding: 14px;
      display: flex;
      justify-content: center;
      align-items: flex-start;
      background: #eef2f6;
      font-family: Arial, Helvetica, sans-serif;
    }

    .remote {
      width: 100%;
      max-width: 390px;
      padding: 16px 14px 18px;
      background: #ffffff;
      border-radius: 24px;
      box-shadow: 0 12px 34px rgba(0, 0, 0, 0.18);
    }

    h1 {
      margin: 0;
      text-align: center;
      color: #172033;
      font-size: 24px;
      cursor: default;
      user-select: none;
    }

    .subtitle {
      margin: 5px 0 12px;
      text-align: center;
      color: #718096;
      font-size: 13px;
    }

    #hiddenTest {
      display: none;
      margin: 0 auto 12px;
      width: 145px;
      min-height: 38px;
      border: 0;
      border-radius: 10px;
      background: #6b7280;
      color: #ffffff;
      font-size: 12px;
      font-weight: bold;
      cursor: pointer;
    }

    .top-controls {
      display: grid;
      grid-template-columns: repeat(2, 1fr);
      gap: 10px;
      margin-bottom: 11px;
    }

    .number-grid {
      display: grid;
      grid-template-columns: repeat(3, 1fr);
      gap: 10px;
    }

    button {
      min-height: 59px;
      border: 0;
      border-radius: 14px;
      background: #edf1f6;
      color: #172033;
      font-size: 21px;
      font-weight: bold;
      cursor: pointer;
      box-shadow:
        0 4px 8px rgba(0, 0, 0, 0.13),
        inset 0 1px 0 rgba(255, 255, 255, 0.8);
      touch-action: manipulation;
    }

    button:active {
      transform: scale(0.95);
      filter: brightness(0.9);
    }

    .on-button {
      background: #269447;
      color: #ffffff;
      font-size: 18px;
    }

    .save-button {
      background: #df2929;
      color: #ffffff;
      font-size: 15px;
    }

    .clear-button {
      background: #f59e0b;
      color: #ffffff;
      font-size: 17px;
    }

    .function-button {
      background: #465267;
      color: #ffffff;
      font-size: 16px;
    }

    .navigation-section {
      margin-top: 14px;
      padding: 14px;
      border-radius: 17px;
      background: #f2f5f9;
    }

    .navigation-title {
      margin-bottom: 10px;
      text-align: center;
      color: #526074;
      font-size: 12px;
      font-weight: bold;
      text-transform: uppercase;
    }

    .direction-pad {
      display: grid;
      grid-template-columns: repeat(2, 1fr);
      gap: 6px;
    }

    .nav-button {
      min-height: 46px;
      background: #263548;
      color: #ffffff;
      font-size: 13px;
    }

    .line-up,
    .line-down,
    .column-left,
    .column-right {
      grid-column: auto;
      grid-row: auto;
    }


    #status {
      min-height: 23px;
      margin-top: 14px;
      text-align: center;
      color: #238441;
      font-size: 14px;
      font-weight: bold;
    }
  </style>
</head>

<body>
  <main class="remote">

    <h1 id="mainHeading" onclick="headingTapped()">
       IDB Display Settings
    </h1>

    <div class="subtitle">
      Version 0.1-IDB.0
    </div>

    <button
      id="hiddenTest"
      onclick="sendAction('test', 'Test 12345')"
    >
      TEST 12345
    </button>

    <section class="top-controls">
      <button
        class="on-button"
        onclick="sendAction('on', 'ON')"
      >
        ON
      </button>

      <button
        class="save-button"
        onclick="sendAction('save', 'Save / OFF')"
      >
        SAVE / OFF
      </button>
    </section>

    <section class="number-grid">
      <button onclick="sendDigit(1)">1</button>
      <button onclick="sendDigit(2)">2</button>
      <button onclick="sendDigit(3)">3</button>

      <button onclick="sendDigit(4)">4</button>
      <button onclick="sendDigit(5)">5</button>
      <button onclick="sendDigit(6)">6</button>

      <button onclick="sendDigit(7)">7</button>
      <button onclick="sendDigit(8)">8</button>
      <button onclick="sendDigit(9)">9</button>

      <button
        class="clear-button"
        onclick="sendAction('clear', 'Clear')"
      >
        CLEAR
      </button>

      <button onclick="sendDigit(0)">0</button>

      <button
        class="function-button"
        onclick="sendAction('dot', 'Dot')"
      >
        DOT
      </button>
    </section>


    <section class="navigation-section">
      <div class="navigation-title">
        Line and column selection
      </div>

      <div class="direction-pad">

        <button
          class="nav-button line-up"
          onclick="sendAction('up', 'Previous line')"
        >
          ▲ LINE
        </button>

        <button
          class="nav-button column-left"
          onclick="sendAction('left', 'Previous column')"
        >
          RIGHT COL
        </button>

        <button
          class="nav-button line-down"
          onclick="sendAction('down', 'Next line')"
        >
          ▼ LINE
        </button>

        <button
          class="nav-button column-right"
          onclick="sendAction('right', 'Next column')"
        >
          LEFT COL
        </button>

      </div>
    </section>

    <div id="status">Ready</div>

  </main>

  <script>
    let statusTimer;
    let headingTapCount = 0;
    let headingTapTimer;

    function headingTapped() {
      headingTapCount++;

      clearTimeout(headingTapTimer);

      headingTapTimer = setTimeout(() => {
        headingTapCount = 0;
      }, 2500);

      if (headingTapCount >= 5) {
        const testButton =
          document.getElementById("hiddenTest");

        testButton.style.display =
          testButton.style.display === "block"
            ? "none"
            : "block";

        headingTapCount = 0;
      }
    }

    function showResult(text, isError) {
      const status = document.getElementById("status");

      status.textContent = text;
      status.style.color = isError
        ? "#c62828"
        : "#238441";

      clearTimeout(statusTimer);

      statusTimer = setTimeout(() => {
        status.textContent = "Ready";
        status.style.color = "#238441";
      }, 1100);
    }

    function request(url, name) {
      const status = document.getElementById("status");

      status.textContent = "Sending " + name + "...";
      status.style.color = "#526074";

      fetch(url, {
        method: "GET",
        cache: "no-store"
      })
      .then(response => {
        return response.json().then(data => ({
          ok: response.ok,
          data: data
        }));
      })
      .then(result => {
        if (!result.ok) {
          throw new Error(
            result.data.message || "Request failed"
          );
        }

        showResult(
          result.data.message || "Sent",
          false
        );
      })
      .catch(error => {
        showResult(
          error.message || "Communication error",
          true
        );
      });
    }


    function sendDigit(value) {
      request(
        "/digit?value=" + value,
        "digit " + value
      );
    }

    function sendAction(action, name) {
      request(
        "/action?name=" + action,
        name
      );
    }
  </script>
</body>
</html>
)HTML";

char nibbleToAscii(uint8_t value) {
  value &= 0x0F;

  if (value <= 9) {
    return static_cast<char>('0' + value);
  }

  return static_cast<char>('A' + value - 10);
}

void sendAsciiHex(uint8_t value) {
  Serial.write(nibbleToAscii(value >> 4));
  Serial.write(nibbleToAscii(value));
}

void sendLinePacket(uint8_t command) {
  Serial.write('L');

  sendAsciiHex(currentColumn);
  sendAsciiHex(currentLine);
  sendAsciiHex(command);

  Serial.write('M');
  Serial.flush();
}

void sendAddressData(
  uint8_t address,
  uint8_t data
) {
  sendAsciiHex(address);
  sendAsciiHex(data);
}

void sendDigitsPacket() {

  uint8_t address =
    static_cast<uint8_t>(currentLine * 2);

  uint8_t data1 =
    static_cast<uint8_t>(
      ((digits[3] & 0x0F) << 4) |
      (digits[2] & 0x0F)
    );

  uint8_t data2 =
    static_cast<uint8_t>(
      ((digits[1] & 0x0F) << 4) |
      (digits[0] & 0x0F)
    );

  Serial.write('a');

  sendAddressData(address++, data1);
  sendAddressData(address++, data2);

  sendAsciiHex(digitFlags & 0x0F);

  Serial.write('b');
  Serial.flush();
}

void clearDigitMemory() {
  for (uint8_t index = 0; index < 4; index++) {
    digits[index] = 0x0F;
  }

  digitFlags = 0x0F;
  numberEntered = false;
}

void turnOn() {
  currentColumn = 0;
  currentLine = 0;

  clearDigitMemory();

  editMode = true;
  numberEntered = false;

  Serial.write('?');
  Serial.flush();
}

void saveAndTurnOff() {
  if (!editMode) {
    return;
  }

  sendLinePacket(0x30);

  editMode = false;
  numberEntered = false;
}

void sendCurrentPositionStart() {
  sendLinePacket(0xC0);
}

void enterDigit(uint8_t value) {
  if (!editMode || value > 9) {
    return;
  }

  if (!numberEntered) {
    clearDigitMemory();
    numberEntered = true;
  }

  digits[3] = digits[2];
  digits[2] = digits[1];
  digits[1] = digits[0];
  digits[0] = value;

  digitFlags =
    static_cast<uint8_t>(
      ((digitFlags << 1) | 0x01) & 0x0F
    );

  sendDigitsPacket();
}

void clearCurrentValue() {
  if (!editMode) {
    return;
  }

  clearDigitMemory();
  sendDigitsPacket();
}

void setDot() {
  if (!editMode) {
    return;
  }

  if (!numberEntered) {
    clearDigitMemory();
    numberEntered = true;
  }

  digitFlags &= 0x0E;

  sendDigitsPacket();
}

uint8_t getCurrentColumnMaxLine() {
  return MAX_LINE_INDEX_BY_COLUMN[currentColumn];
}

void moveToPreviousLine() {
  if (!editMode) {
    return;
  }

  if (currentLine == 0) {
    currentLine = getCurrentColumnMaxLine();
  } else {
    currentLine--;
  }

  numberEntered = false;
  sendCurrentPositionStart();
}

void moveToNextLine() {
  if (!editMode) {
    return;
  }

  if (currentLine >= getCurrentColumnMaxLine()) {
    currentLine = 0;
  } else {
    currentLine++;
  }

  numberEntered = false;
  sendCurrentPositionStart();
}

void moveToPreviousColumn() {
  if (!editMode) {
    return;
  }

  if (currentColumn == 0) {
    currentColumn = MAX_COLUMN_INDEX;
  } else {
    currentColumn--;
  }

  uint8_t maxLine = getCurrentColumnMaxLine();
  if (currentLine > maxLine) {
    currentLine = maxLine;
  }

  numberEntered = false;
  sendCurrentPositionStart();
}

void moveToNextColumn() {
  if (!editMode) {
    return;
  }

  if (currentColumn >= MAX_COLUMN_INDEX) {
    currentColumn = 0;
  } else {
    currentColumn++;
  }

  uint8_t maxLine = getCurrentColumnMaxLine();
  if (currentLine > maxLine) {
    currentLine = maxLine;
  }

  numberEntered = false;
  sendCurrentPositionStart();
}


void setCurrentPosition(
  uint8_t column,
  uint8_t line
) {
  currentColumn = column;
  currentLine = line;
  numberEntered = false;
  sendCurrentPositionStart();
}

void sendMenu() {
  Serial.write('M');
  Serial.flush();
}

void sendTestValue() {
  if (!editMode) {
    turnOn();
    delay(20);
  }

  digits[3] = 1;
  digits[2] = 2;
  digits[1] = 3;
  digits[0] = 4;

  digitFlags = 0x0F;
  numberEntered = true;

  sendDigitsPacket();
}

void sendJson(
  int statusCode,
  const String& message
) {
  String response;
  response.reserve(100);

  response = "{";

  response += "\"message\":\"";
  response += message;
  response += "\",";

  response += "\"column\":";
  response += String(currentColumn);
  response += ",";

  response += "\"line\":";
  response += String(currentLine);

  response += "}";

  server.send(
    statusCode,
    "application/json",
    response
  );
}

void handleRoot() {
  server.send_P(
    200,
    "text/html",
    PAGE
  );
}

void handleDigit() {
  if (!server.hasArg("value")) {
    sendJson(400, "Missing digit");
    return;
  }

  if (!editMode) {
    sendJson(409, "Press ON first");
    return;
  }

  String valueText = server.arg("value");

  if (
    valueText.length() != 1 ||
    valueText[0] < '0' ||
    valueText[0] > '9'
  ) {
    sendJson(400, "Invalid digit");
    return;
  }

  uint8_t value =
    static_cast<uint8_t>(
      valueText[0] - '0'
    );

  enterDigit(value);

  sendJson(200, "Digit sent");
}

void handleAction() {
  if (!server.hasArg("name")) {
    sendJson(400, "Missing action");
    return;
  }

  String action = server.arg("name");

  if (action == "on") {
    turnOn();
    sendJson(200, "ON sent");
    return;
  }

  if (action == "save") {
    if (!editMode) {
      sendJson(409, "Press ON first");
      return;
    }

    saveAndTurnOff();
    sendJson(200, "Saved and turned OFF");
    return;
  }

  if (action == "clear") {
    if (!editMode) {
      sendJson(409, "Press ON first");
      return;
    }

    clearCurrentValue();
    sendJson(200, "Current value cleared");
    return;
  }

  if (action == "dot") {
    if (!editMode) {
      sendJson(409, "Press ON first");
      return;
    }

    setDot();
    sendJson(200, "Dot sent");
    return;
  }

  if (action == "up") {
    if (!editMode) {
      sendJson(409, "Press ON first");
      return;
    }

    moveToPreviousLine();
    sendJson(200, "Previous line selected");
    return;
  }

  if (action == "down") {
    if (!editMode) {
      sendJson(409, "Press ON first");
      return;
    }

    moveToNextLine();
    sendJson(200, "Next line selected");
    return;
  }

  if (action == "left") {
    if (!editMode) {
      sendJson(409, "Press ON first");
      return;
    }

    moveToPreviousColumn();
    sendJson(200, "Previous column selected");
    return;
  }

  if (action == "right") {
    if (!editMode) {
      sendJson(409, "Press ON first");
      return;
    }

    moveToNextColumn();
    sendJson(200, "Next column selected");
    return;
  }


  if (action == "set") {
    if (!editMode) {
      sendJson(409, "Press ON first");
      return;
    }

    if (!server.hasArg("column") || !server.hasArg("line")) {
      sendJson(400, "Missing column or line");
      return;
    }

    int column = server.arg("column").toInt();
    int line = server.arg("line").toInt();

    if (
      column < 0 || column > MAX_COLUMN_INDEX ||
      line < 0 ||
      line > MAX_LINE_INDEX_BY_COLUMN[column]
    ) {
      sendJson(400, "Invalid column or line");
      return;
    }

    setCurrentPosition(
      static_cast<uint8_t>(column),
      static_cast<uint8_t>(line)
    );

    sendJson(200, "Line and column updated");
    return;
  }

  if (action == "menu") {
    sendMenu();
    sendJson(200, "Menu sent");
    return;
  }

  if (action == "test") {
    sendTestValue();
    sendJson(200, "Test value 12345 sent");
    return;
  }

  sendJson(400, "Unknown action");
}

void handleNotFound() {
  sendJson(404, "Page not found");
}

void setup() {

  Serial.begin(
    CONTROLLER_BAUD,
    SERIAL_8N1
  );

  delay(100);

  WiFi.mode(WIFI_AP);

  WiFi.softAP(
    AP_SSID,
    AP_PASSWORD
  );

  server.on("/", HTTP_GET, handleRoot);
  server.on("/digit", HTTP_GET, handleDigit);
  server.on("/action", HTTP_GET, handleAction);
  server.onNotFound(handleNotFound);

  server.begin();
}

void loop() {
  server.handleClient();
  yield();
}