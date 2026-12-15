#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

// ================================================================
// ESP8266 countdown controller - HARDWARE UART0 ONLY
// ================================================================
// UART wiring:
//   ESP8266 TX0 / GPIO1  --->  Arduino UNO RX / D0
//   ESP8266 RX0 / GPIO3  <---  Arduino UNO TX / D1  (NOT REQUIRED)
//   GND                  --->  GND
//
// The current design is one-way ESP8266 -> UNO, so only TX0->RX0 + GND
// are required. Do NOT use SoftwareSerial or any other GPIO for UART.
//
// IMPORTANT:
// UART0 is also the ESP8266 programming/USB serial port. This sketch
// intentionally prints NO debug messages to Serial because they would be
// delivered to the UNO as data.
// ================================================================

static const char AP_SSID[] = "DTTIMER02";
static const char AP_PASSWORD[] = "12345678";
static const uint32_t LINK_BAUD = 9600UL;

ESP8266WebServer server(80);

static const uint32_t MAX_SECONDS =
  9999UL * 86400UL + 23UL * 3600UL + 59UL * 60UL + 59UL;

uint32_t lastSetSeconds = 0UL;

void sendUnoCommand(const String &command) {
  Serial.println(command);   // Hardware UART0 TX pin (GPIO1)
  Serial.flush();
}

void redirectHome() {
  server.sendHeader(F("Location"), F("/"), true);
  server.send(303, F("text/plain"), "");
}

uint32_t readNumber(const char *name, uint32_t maxValue) {
  if (!server.hasArg(name)) return 0;
  String value = server.arg(name);
  value.trim();
  if (!value.length()) return 0;

  char *endPtr = nullptr;
  unsigned long parsed = strtoul(value.c_str(), &endPtr, 10);
  if (endPtr == value.c_str() || *endPtr != '\0') return 0;
  if (parsed > maxValue) parsed = maxValue;
  return (uint32_t)parsed;
}

const char PAGE_HEAD[] PROGMEM = R"HTML(
<!doctype html>
<html>
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Digitech Countdown</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#0c1320;color:#fff;font-family:Arial,Helvetica,sans-serif}main{max-width:650px;margin:auto;padding:18px}.card{background:#162234;border:1px solid #2b405a;border-radius:18px;padding:20px}h1{margin:0 0 8px;font-size:28px}.sub{color:#9dafc4;font-size:13px;line-height:1.5;margin-bottom:18px}.units{display:grid;grid-template-columns:repeat(4,1fr);gap:8px}label{font-size:12px;color:#bdc9d7;text-align:center;font-weight:bold}input{width:100%;margin-top:7px;padding:13px 4px;border:1px solid #405976;border-radius:10px;background:#0b1523;color:#fff;text-align:center;font-size:20px;font-weight:bold}.set{width:100%;margin-top:15px;padding:14px;border:0;border-radius:10px;background:#176db0;color:#fff;font-size:15px;font-weight:bold}.buttons{display:grid;grid-template-columns:repeat(3,1fr);gap:9px;margin-top:12px}.buttons a{display:block;text-decoration:none;text-align:center;padding:14px 8px;border-radius:10px;color:#fff;font-weight:bold}.start{background:#197449}.pause{background:#80591e}.reset{background:#394b60}.info{margin-top:18px;text-align:center;color:#91a3b8;font-size:12px;line-height:1.6}@media(max-width:480px){main{padding:10px}.card{padding:14px}.units{gap:5px}.buttons{grid-template-columns:1fr}}
</style>
</head>
<body><main><div class="card"><h1>Countdown Timer</h1>
<div class="sub">Mfd by: Infra Digitech Pvt Ltd . http://infra-digitech.com.
<form action="/set" method="get"><div class="units">
)HTML";

const char PAGE_TAIL[] PROGMEM = R"HTML(
</div><button class="set" type="submit">SET TIMER</button></form>
<div class="buttons">
<a class="start" href="/start">START</a>
<a class="pause" href="/pause">STOP</a>
<a class="reset" href="/reset">RESET</a>
</div>
<div class="info">Wi-Fi: <b>Digitechclock</b> &nbsp; Password: <b>clock123</b><br>Open <b>192.168.4.1</b></div>
</div></main></body></html>
)HTML";

void handleRoot() {
  uint32_t days = lastSetSeconds / 86400UL;
  uint8_t hours = (lastSetSeconds % 86400UL) / 3600UL;
  uint8_t mins = (lastSetSeconds % 3600UL) / 60UL;
  uint8_t secs = lastSetSeconds % 60UL;

  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.sendHeader(F("Cache-Control"), F("no-store"));
  server.send(200, F("text/html; charset=utf-8"), "");
  server.sendContent_P(PAGE_HEAD);

  String s;
  s.reserve(500);
  s += F("<label>Days<input name='d' type='number' min='0' max='9999' value='"); s += days; s += F("'></label>");
  s += F("<label>Hours<input name='h' type='number' min='0' max='23' value='"); s += hours; s += F("'></label>");
  s += F("<label>Mins<input name='m' type='number' min='0' max='59' value='"); s += mins; s += F("'></label>");
  s += F("<label>Secs<input name='s' type='number' min='0' max='59' value='"); s += secs; s += F("'></label>");
  server.sendContent(s);
  server.sendContent_P(PAGE_TAIL);
  server.sendContent("");
}

void handleSet() {
  uint32_t days  = readNumber("d", 9999UL);
  uint32_t hours = readNumber("h", 23UL);
  uint32_t mins  = readNumber("m", 59UL);
  uint32_t secs  = readNumber("s", 59UL);

  uint32_t total = days * 86400UL + hours * 3600UL + mins * 60UL + secs;
  if (total >= 1UL && total <= MAX_SECONDS) {
    lastSetSeconds = total;
    sendUnoCommand(String(F("SET,")) + total);
  }
  redirectHome();
}

void handleStart() {
  sendUnoCommand(F("START"));
  redirectHome();
}

void handlePause() {
  sendUnoCommand(F("PAUSE"));
  redirectHome();
}

void handleReset() {
  sendUnoCommand(F("RESET"));
  redirectHome();
}

void setup() {
  // UART0 hardware serial: TX0=GPIO1, RX0=GPIO3
  Serial.begin(LINK_BAUD);
  Serial.setDebugOutput(false);

  WiFi.persistent(false);
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(IPAddress(192,168,4,1), IPAddress(192,168,4,1), IPAddress(255,255,255,0));
  WiFi.softAP(AP_SSID, AP_PASSWORD);

  server.on("/", HTTP_GET, handleRoot);
  server.on("/set", HTTP_GET, handleSet);
  server.on("/start", HTTP_GET, handleStart);
  server.on("/pause", HTTP_GET, handlePause);
  server.on("/reset", HTTP_GET, handleReset);
  server.onNotFound([]() {
    server.sendHeader(F("Location"), F("/"), true);
    server.send(302, F("text/plain"), "");
  });
  server.begin();
}

void loop() {
  server.handleClient();
  yield();
}