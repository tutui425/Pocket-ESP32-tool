/*
  ESP32Pocket v1.6 - ESP32-S3 N16R8 (2025-V1.4)
  USB keyboard: EspUsbHost 2.x (native USB D-/D+ = GPIO19/20)
  OLED: SSD1306 128x64 I2C 0x3C, SDA=8 SCL=9
  RTC: DS3231 on the same I2C bus (0x68)
  Audio: MAX98357A I2S BCLK=16 WS=17 DIN=18
  RGB: WS2812 on GPIO48

  Keyboard:
    Up/Down       navigate / change values
    Left/Right    switch pages / adjust values
    Enter         select / start-stop
    Esc           back
    Space         pause/resume
    R             restart Snake / reset stopwatch
    F1            system information

  Required libraries:
    EspUsbHost 2.x
    Adafruit SSD1306
    Adafruit GFX
    RTClib (Adafruit)
    Adafruit NeoPixel

  Arduino-ESP32 core: 4.0.0
*/

#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Update.h>
#include <Preferences.h>
#include <esp_system.h>
#include <EspUsbHost.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <RTClib.h>
#include <Adafruit_NeoPixel.h>
#include <ESP_I2S.h>
#include <math.h>

// ---------------- Hardware ----------------
static constexpr int PIN_SDA = 8;
static constexpr int PIN_SCL = 9;
static constexpr int PIN_I2S_BCLK = 16;
static constexpr int PIN_I2S_WS = 17;
static constexpr int PIN_I2S_DOUT = 18;
static constexpr int PIN_RGB = 48;
static constexpr int OLED_W = 128;
static constexpr int OLED_H = 64;

Adafruit_SSD1306 oled(OLED_W, OLED_H, &Wire, -1);
RTC_DS3231 rtc;
Adafruit_NeoPixel rgb(1, PIN_RGB, NEO_GRB + NEO_KHZ800);
I2SClass i2s;
EspUsbHost usb;
WebServer server(80);
Preferences prefs;

// ---------------- Wi-Fi / Web ----------------
String apName = "PocketESP";
String apPassword = "12345678"; // Change this before sharing the firmware.
String webMessage = "ESP32Pocket v1.6";
bool wifiEnabled = true;
bool webReady = false;

// ---------------- Input queue ----------------
// USB callbacks run in the USB task; UI state is only changed in loop().
QueueHandle_t keyQueue;
struct KeyEvent { uint8_t key; bool pressed; };
volatile bool keyboardConnected = false;

// HID Keyboard/Keypad usages
static constexpr uint8_t KEY_ENTER = 0x28;
static constexpr uint8_t KEY_ESC   = 0x29;
static constexpr uint8_t KEY_SPACE = 0x2C;
static constexpr uint8_t KEY_UP    = 0x52;
static constexpr uint8_t KEY_DOWN  = 0x51;
static constexpr uint8_t KEY_LEFT  = 0x50;
static constexpr uint8_t KEY_RIGHT = 0x4F;
static constexpr uint8_t KEY_R     = 0x15;
static constexpr uint8_t KEY_F1    = 0x3A;
static constexpr uint8_t KEY_PLUS  = 0x2E; // '=' key on US layout; +/- handling is also via arrows

// ---------------- Apps / UI ----------------
enum Screen : uint8_t {
  SCR_MENU, SCR_CLOCK, SCR_CALENDAR, SCR_SET_TIME,
  SCR_STOPWATCH, SCR_TIMER, SCR_SNAKE, SCR_SETTINGS,
  SCR_SYSTEM, SCR_MESSAGE
};
Screen screenNow = SCR_MENU;
const char* menuNames[] = {
  "Relogio", "Calendario", "Ajustar data/hora", "Cronometro",
  "Timer", "Snake", "Configuracoes", "Sistema"
};
constexpr uint8_t MENU_COUNT = sizeof(menuNames) / sizeof(menuNames[0]);
int menuIndex = 0;
int calendarOffset = 0;
uint32_t lastActivity = 0;
uint32_t lastFrame = 0;
bool displaySleeping = false;
uint8_t contrast = 180;
uint8_t volume = 55;
bool soundEnabled = true;
uint16_t screenTimeoutSec = 15;

// ---------------- Stopwatch / timer ----------------
bool stopwatchRunning = false;
uint64_t stopwatchAccumMs = 0;
uint32_t stopwatchStartedAt = 0;

uint16_t timerMinutes = 1;
uint32_t timerDurationMs = 60000;
uint32_t timerStartedAt = 0;
bool timerRunning = false;
bool timerPaused = false;
uint32_t timerPausedRemaining = 0;
bool timerExpired = false;

// ---------------- Snake ----------------
static constexpr int CELL = 4;
static constexpr int GRID_W = OLED_W / CELL;
static constexpr int GRID_H = 13; // mantém todas as células dentro dos 64 px
static constexpr int SNAKE_MAX = 180;
struct Cell { int8_t x; int8_t y; };
Cell snakeBody[SNAKE_MAX];
int snakeLen = 5;
int snakeDX = 1, snakeDY = 0;
Cell foodCell{20, 5};
uint32_t snakeTick = 0;
uint16_t snakeScore = 0;
bool snakeGameOver = false;

// ---------------- Time editing ----------------
int editField = 0; // 0 year, 1 month, 2 day, 3 hour, 4 minute
int editYear = 2026, editMonth = 1, editDay = 1, editHour = 12, editMinute = 0;

// ---------------- Helpers ----------------
void setRgb(uint8_t r, uint8_t g, uint8_t b) {
  rgb.setPixelColor(0, rgb.Color(r, g, b));
  rgb.show();
}

void audioTone(uint16_t frequency, uint16_t durationMs) {
  if (!soundEnabled || volume == 0) return;
  static int16_t samples[256];
  const uint32_t sampleRate = 22050;
  uint32_t total = sampleRate * durationMs / 1000;
  uint32_t done = 0;
  while (done < total) {
    size_t n = min((uint32_t)256, total - done);
    for (size_t i = 0; i < n; ++i) {
      float t = float(done + i) / sampleRate;
      float envelope = min(1.0f, float(total - done - i) / 180.0f);
      samples[i] = int16_t(sin(2.0f * PI * frequency * t) * 9000.0f *
                           (float(volume) / 100.0f) * envelope);
    }
    i2s.write((uint8_t*)samples, n * sizeof(int16_t));
    done += n;
  }
}

void beep(uint16_t f = 880, uint16_t d = 70) {
  audioTone(f, d);
}

void showMessage(const String& msg) {
  webMessage = msg;
  screenNow = SCR_MESSAGE;
}

void saveSettings() {
  prefs.begin("pocket", false);
  prefs.putUChar("contrast", contrast);
  prefs.putUChar("volume", volume);
  prefs.putBool("sound", soundEnabled);
  prefs.putBool("wifi", wifiEnabled);
  prefs.putUShort("timeout", screenTimeoutSec);
  prefs.end();
}

void loadSettings() {
  prefs.begin("pocket", true);
  contrast = prefs.getUChar("contrast", 180);
  volume = prefs.getUChar("volume", 55);
  soundEnabled = prefs.getBool("sound", true);
  wifiEnabled = prefs.getBool("wifi", true);
  screenTimeoutSec = prefs.getUShort("timeout", 15);
  prefs.end();
  if (contrast < 10) contrast = 10;
  if (volume > 100) volume = 100;
  if (screenTimeoutSec > 300) screenTimeoutSec = 300;
}

void touchActivity() {
  lastActivity = millis();
  if (displaySleeping) {
    displaySleeping = false;
    oled.ssd1306_command(SSD1306_DISPLAYON);
  }
}

void startSnake() {
  snakeLen = 5;
  snakeDX = 1; snakeDY = 0;
  snakeScore = 0;
  snakeGameOver = false;
  for (int i = 0; i < snakeLen; ++i) {
    snakeBody[i] = {int8_t(8 - i), int8_t(6)};
  }
  foodCell = {int8_t(random(0, GRID_W)), int8_t(random(0, GRID_H))};
  snakeTick = millis();
}

void spawnFood() {
  bool occupied;
  do {
    occupied = false;
    foodCell = {int8_t(random(0, GRID_W)), int8_t(random(0, GRID_H))};
    for (int i = 0; i < snakeLen; ++i)
      if (snakeBody[i].x == foodCell.x && snakeBody[i].y == foodCell.y) occupied = true;
  } while (occupied);
}

void startEditTime() {
  DateTime n = rtc.now();
  editYear = n.year(); editMonth = n.month(); editDay = n.day();
  editHour = n.hour(); editMinute = n.minute();
  editField = 0;
}

int daysInMonth(int year, int month) {
  static const uint8_t days[] = {31,28,31,30,31,30,31,31,30,31,30,31};
  if (month == 2 && ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0)) return 29;
  return days[month - 1];
}

void adjustEditedValue(int delta) {
  switch (editField) {
    case 0: editYear = constrain(editYear + delta, 2000, 2099); break;
    case 1: editMonth = constrain(editMonth + delta, 1, 12); break;
    case 2: editDay = constrain(editDay + delta, 1, 31); break;
    case 3: editHour = (editHour + delta + 24) % 24; break;
    case 4: editMinute = (editMinute + delta + 60) % 60; break;
  }
  if (editField == 0 || editField == 1) editDay = min(editDay, daysInMonth(editYear, editMonth));
  if (editField == 2) editDay = constrain(editDay, 1, daysInMonth(editYear, editMonth));
}

void saveEditedTime() {
  editDay = constrain(editDay, 1, daysInMonth(editYear, editMonth));
  rtc.adjust(DateTime(editYear, editMonth, editDay, editHour, editMinute, 0));
  beep(1200, 100);
  screenNow = SCR_MENU;
}

String formatDate(const DateTime& t) {
  char b[20];
  snprintf(b, sizeof(b), "%02d/%02d/%04d", t.day(), t.month(), t.year());
  return String(b);
}

// ---------------- Web panel ----------------
bool webAuthorized() {
  if (!server.authenticate("admin", apPassword.c_str())) {
    server.requestAuthentication();
    return false;
  }
  return true;
}

void setupWeb() {
  server.on("/", HTTP_GET, []() {
    if (!webAuthorized()) return;
    String html =
      "<!doctype html><html><head><meta name='viewport' content='width=device-width,initial-scale=1'>"
      "<title>ESP32Pocket</title></head><body style='font-family:Arial;max-width:600px;margin:30px auto'>"
      "<h2>ESP32Pocket v1.6</h2><p>AP: " + apName + " | IP: " + WiFi.softAPIP().toString() + "</p>"
      "<form method='POST' action='/message'>Mensagem OLED: <input name='msg' maxlength='100'>"
      "<button>Enviar</button></form><hr><h3>Atualizacao OTA</h3>"
      "<form method='POST' action='/update' enctype='multipart/form-data'>"
      "<input type='file' name='firmware' accept='.bin' required><button>Atualizar firmware</button></form>"
      "<p>Login: admin | Senha: senha do ponto de acesso</p></body></html>";
    server.send(200, "text/html; charset=utf-8", html);
  });

  server.on("/message", HTTP_POST, []() {
    if (!webAuthorized()) return;
    if (server.hasArg("msg")) webMessage = server.arg("msg").substring(0, 100);
    server.send(200, "text/plain; charset=utf-8", "Mensagem enviada ao Pocket.");
  });

  server.on("/update", HTTP_POST,
    []() {
      if (!webAuthorized()) return;
      bool ok = !Update.hasError();
      server.send(200, "text/plain", ok ? "Firmware recebido. Reiniciando..." : "Falha na atualizacao.");
      if (ok) {
        delay(500);
        ESP.restart();
      }
    },
    []() {
      HTTPUpload& upload = server.upload();
      if (upload.status == UPLOAD_FILE_START) {
        if (!webAuthorized()) return;
        if (!Update.begin(UPDATE_SIZE_UNKNOWN)) Update.printError(Serial);
      } else if (upload.status == UPLOAD_FILE_WRITE) {
        if (Update.write(upload.buf, upload.currentSize) != upload.currentSize)
          Update.printError(Serial);
      } else if (upload.status == UPLOAD_FILE_END) {
        if (!Update.end(true)) Update.printError(Serial);
      }
    }
  );
  server.begin();
  webReady = true;
}

void startWiFi() {
  if (!wifiEnabled) return;
  WiFi.mode(WIFI_AP);
  WiFi.softAP(apName.c_str(), apPassword.c_str());
  setupWeb();
}

void stopWiFi() {
  if (webReady) {
    server.stop();
    webReady = false;
  }
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
}

// ---------------- USB keyboard ----------------
void setupKeyboard() {
  keyQueue = xQueueCreate(24, sizeof(KeyEvent));
  usb.setKeyboardLayout(ESP_USB_HOST_KEYBOARD_LAYOUT_PT_BR);
  usb.onKeyboard([](const EspUsbHostKeyboardEvent& e) {
    KeyEvent k{e.keycode, e.pressed};
    if (keyQueue) xQueueSend(keyQueue, &k, 0);
  });
  usb.onDeviceConnected([](const EspUsbHostDeviceInfo& d) {
    if (d.supported) keyboardConnected = true;
  });
  usb.onDeviceDisconnected([](const EspUsbHostDeviceInfo& d) {
    keyboardConnected = false;
  });
  if (!usb.begin()) {
    Serial.printf("USB Host error: %s\n", usb.lastErrorName());
  }
}

// ---------------- Input handling ----------------
void handleKey(uint8_t key) {
  touchActivity();

  if (key == KEY_F1) {
    screenNow = SCR_SYSTEM;
    beep(1000, 50);
    return;
  }

  if (screenNow == SCR_MESSAGE) {
    if (key == KEY_ESC || key == KEY_ENTER) screenNow = SCR_MENU;
    return;
  }

  switch (screenNow) {
    case SCR_MENU:
      if (key == KEY_UP) menuIndex = (menuIndex - 1 + MENU_COUNT) % MENU_COUNT;
      else if (key == KEY_DOWN) menuIndex = (menuIndex + 1) % MENU_COUNT;
      else if (key == KEY_ENTER) {
        switch (menuIndex) {
          case 0: screenNow = SCR_CLOCK; break;
          case 1: calendarOffset = 0; screenNow = SCR_CALENDAR; break;
          case 2: startEditTime(); screenNow = SCR_SET_TIME; break;
          case 3: screenNow = SCR_STOPWATCH; break;
          case 4: screenNow = SCR_TIMER; break;
          case 5: startSnake(); screenNow = SCR_SNAKE; break;
          case 6: screenNow = SCR_SETTINGS; break;
          case 7: screenNow = SCR_SYSTEM; break;
        }
      }
      break;

    case SCR_CLOCK:
      if (key == KEY_ESC) screenNow = SCR_MENU;
      else if (key == KEY_LEFT) screenNow = SCR_CALENDAR;
      break;

    case SCR_CALENDAR:
      if (key == KEY_ESC) screenNow = SCR_MENU;
      else if (key == KEY_LEFT) --calendarOffset;
      else if (key == KEY_RIGHT) ++calendarOffset;
      break;

    case SCR_SET_TIME:
      if (key == KEY_ESC) screenNow = SCR_MENU;
      else if (key == KEY_LEFT) editField = (editField + 4) % 5;
      else if (key == KEY_RIGHT) editField = (editField + 1) % 5;
      else if (key == KEY_UP) adjustEditedValue(1);
      else if (key == KEY_DOWN) adjustEditedValue(-1);
      else if (key == KEY_ENTER) saveEditedTime();
      break;

    case SCR_STOPWATCH:
      if (key == KEY_ESC) { stopwatchRunning = false; stopwatchAccumMs = 0; screenNow = SCR_MENU; }
      else if (key == KEY_ENTER || key == KEY_SPACE) {
        if (stopwatchRunning) {
          stopwatchAccumMs += millis() - stopwatchStartedAt;
          stopwatchRunning = false;
        } else {
          stopwatchStartedAt = millis();
          stopwatchRunning = true;
        }
      } else if (key == KEY_R) { stopwatchRunning = false; stopwatchAccumMs = 0; }
      break;

    case SCR_TIMER:
      if (key == KEY_ESC) { timerRunning = false; timerPaused = false; timerExpired = false; setRgb(0,0,0); screenNow = SCR_MENU; }
      else if (!timerRunning && !timerPaused && key == KEY_UP) timerMinutes = (uint16_t)min((int)timerMinutes + 1, 999);
      else if (!timerRunning && !timerPaused && key == KEY_DOWN) timerMinutes = (uint16_t)max(1, (int)timerMinutes - 1);
      else if (key == KEY_ENTER) {
        if (!timerRunning && !timerPaused && timerMinutes > 0) {
          timerDurationMs = uint32_t(timerMinutes) * 60000UL;
          timerStartedAt = millis();
          timerRunning = true; timerExpired = false;
        } else if (timerRunning) {
          timerPausedRemaining = timerDurationMs - (millis() - timerStartedAt);
          timerRunning = false; timerPaused = true;
        } else if (timerPaused) {
          timerDurationMs = timerPausedRemaining;
          timerStartedAt = millis();
          timerRunning = true; timerPaused = false;
        }
      }
      break;

    case SCR_SNAKE:
      if (key == KEY_ESC) screenNow = SCR_MENU;
      else if (key == KEY_R) startSnake();
      else if (key == KEY_UP && snakeDY != 1) { snakeDX = 0; snakeDY = -1; }
      else if (key == KEY_DOWN && snakeDY != -1) { snakeDX = 0; snakeDY = 1; }
      else if (key == KEY_LEFT && snakeDX != 1) { snakeDX = -1; snakeDY = 0; }
      else if (key == KEY_RIGHT && snakeDX != -1) { snakeDX = 1; snakeDY = 0; }
      break;

    case SCR_SETTINGS:
      if (key == KEY_ESC) { saveSettings(); screenNow = SCR_MENU; }
      else if (key == KEY_UP) contrast = min<int>(255, contrast + 10);
      else if (key == KEY_DOWN) contrast = max<int>(10, contrast - 10);
      else if (key == KEY_LEFT) volume = max<int>(0, volume - 5);
      else if (key == KEY_RIGHT) volume = min<int>(100, volume + 5);
      else if (key == KEY_SPACE) soundEnabled = !soundEnabled;
      else if (key == KEY_ENTER) {
        wifiEnabled = !wifiEnabled;
        if (wifiEnabled) startWiFi(); else stopWiFi();
      }
      oled.ssd1306_command(SSD1306_SETCONTRAST);
      oled.ssd1306_command(contrast);
      break;

    case SCR_SYSTEM:
      if (key == KEY_ESC || key == KEY_ENTER) screenNow = SCR_MENU;
      break;

    default: break;
  }
}

void pollKeyboard() {
  if (!keyQueue) return;
  KeyEvent e;
  while (xQueueReceive(keyQueue, &e, 0) == pdTRUE) {
    if (e.pressed) handleKey(e.key);
  }
}

// ---------------- Drawing ----------------
void drawHeader(const char* title) {
  oled.setTextSize(1);
  oled.setTextColor(SSD1306_WHITE);
  oled.setCursor(0, 0);
  oled.print(title);
  oled.drawFastHLine(0, 9, OLED_W, SSD1306_WHITE);
}

void drawMenu() {
  drawHeader("ESP32Pocket v1.6");
  for (int i = 0; i < MENU_COUNT; ++i) {
    int y = 12 + i * 6;
    if (i == menuIndex) {
      oled.fillRect(0, y - 1, OLED_W, 7, SSD1306_WHITE);
      oled.setTextColor(SSD1306_BLACK);
    } else oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(3, y);
    oled.print(menuNames[i]);
  }
  oled.setTextColor(SSD1306_WHITE);
  oled.setCursor(103, 56);
  oled.print(keyboardConnected ? "USB+" : "USB-");
}

void drawClock() {
  DateTime n = rtc.now();
  drawHeader("RELOGIO  [ESC]");
  oled.setTextSize(2);
  oled.setCursor(14, 20);
  char t[12];
  snprintf(t, sizeof(t), "%02d:%02d:%02d", n.hour(), n.minute(), n.second());
  oled.print(t);
  oled.setTextSize(1);
  oled.setCursor(18, 48);
  oled.print(formatDate(n));
}

void drawCalendar() {
  DateTime now = rtc.now();
  DateTime first(now.year(), now.month(), 1, 0, 0, 0);
  int monthIndex = int(now.year()) * 12 + int(now.month()) - 1 + calendarOffset;
  int year = monthIndex / 12;
  int month = monthIndex % 12 + 1;
  DateTime monthFirst(year, month, 1, 0, 0, 0);
  int days = 31;
  while (days > 28) {
    int y = year, m = month + 1;
    if (m == 13) { m = 1; ++y; }
    if (DateTime(y, m, 1, 0, 0, 0).unixtime() -
        monthFirst.unixtime() >= uint32_t(days) * 86400UL) break;
    --days;
  }
  drawHeader("CALENDARIO  [ESC]");
  char title[20];
  snprintf(title, sizeof(title), "%02d/%04d", month, year);
  oled.setCursor(49, 1); oled.print(title);
  oled.setCursor(2, 13); oled.print("D S T Q Q S S");
  int weekday = monthFirst.dayOfTheWeek(); // 0 = Sunday
  for (int d = 1; d <= days; ++d) {
    int cell = weekday + d - 1;
    int x = (cell % 7) * 18 + 3;
    int y = 22 + (cell / 7) * 7;
    if (year == now.year() && month == now.month() && d == now.day()) {
      oled.fillRect(x - 2, y - 1, 15, 8, SSD1306_WHITE);
      oled.setTextColor(SSD1306_BLACK);
    } else oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(x, y);
    oled.print(d);
    oled.setTextColor(SSD1306_WHITE);
  }
  oled.setCursor(0, 57); oled.print("< mes anterior       proximo mes >");
}

void drawSetTime() {
  drawHeader("AJUSTAR DATA/HORA");
  const char* labels[] = {"Ano", "Mes", "Dia", "Hora", "Minuto"};
  int vals[] = {editYear, editMonth, editDay, editHour, editMinute};
  for (int i = 0; i < 5; ++i) {
    int x = (i % 3) * 42;
    int y = 18 + (i / 3) * 20;
    oled.setCursor(x, y); oled.print(labels[i]);
    oled.setCursor(x, y + 9);
    if (i == editField) oled.print("[");
    oled.print(vals[i]);
    if (i == editField) oled.print("]");
  }
  oled.setCursor(0, 56); oled.print("Setas ajustam  ENTER salva");
}

void drawStopwatch() {
  uint64_t elapsed = stopwatchAccumMs;
  if (stopwatchRunning) elapsed += millis() - stopwatchStartedAt;
  uint32_t centis = (elapsed / 10) % 100;
  uint32_t secs = (elapsed / 1000) % 60;
  uint32_t mins = (elapsed / 60000) % 100;
  drawHeader("CRONOMETRO");
  oled.setTextSize(2); oled.setCursor(8, 24);
  char b[18]; snprintf(b, sizeof(b), "%02lu:%02lu.%02lu",
    (unsigned long)mins, (unsigned long)secs, (unsigned long)centis);
  oled.print(b);
  oled.setTextSize(1); oled.setCursor(0, 54);
  oled.print(stopwatchRunning ? "ENTER pausa  R zera" : "ENTER inicia  R zera");
}

void drawTimer() {
  uint32_t remaining = timerPaused ? timerPausedRemaining :
    (timerRunning ? (timerDurationMs - min(timerDurationMs, millis() - timerStartedAt)) : 0);
  drawHeader("TIMER");
  oled.setTextSize(2); oled.setCursor(25, 22);
  char b[12]; snprintf(b, sizeof(b), "%02lu:%02lu",
    (unsigned long)(remaining / 60000), (unsigned long)((remaining / 1000) % 60));
  if (!timerRunning && !timerPaused && !timerExpired) {
    snprintf(b, sizeof(b), "%02u:00", timerMinutes);
  }
  oled.print(b);
  oled.setTextSize(1); oled.setCursor(0, 54);
  if (timerExpired) oled.print("TEMPO ESGOTADO! ESC sai");
  else oled.print(timerRunning ? "ENTER pausa" : (timerPaused ? "ENTER continua" : "UP/DOWN minutos ENTER"));
}

void drawSnake() {
  drawHeader("SNAKE");
  oled.setCursor(92, 1); oled.print(snakeScore);
  for (int i = 0; i < snakeLen; ++i) {
    oled.fillRect(snakeBody[i].x * CELL, 10 + snakeBody[i].y * CELL, CELL - 1, CELL - 1, SSD1306_WHITE);
  }
  oled.fillRect(foodCell.x * CELL, 10 + foodCell.y * CELL, CELL - 1, CELL - 1, SSD1306_WHITE);
  if (snakeGameOver) {
    oled.fillRect(22, 25, 84, 20, SSD1306_BLACK);
    oled.drawRect(22, 25, 84, 20, SSD1306_WHITE);
    oled.setCursor(31, 31); oled.print("FIM DE JOGO");
    oled.setCursor(30, 39); oled.print("R reinicia");
  }
}

void updateSnake() {
  if (snakeGameOver || millis() - snakeTick < 150) return;
  snakeTick = millis();
  Cell next{int8_t(snakeBody[0].x + snakeDX), int8_t(snakeBody[0].y + snakeDY)};
  if (next.x < 0 || next.x >= GRID_W || next.y < 0 || next.y >= GRID_H) {
    snakeGameOver = true; beep(180, 250); return;
  }
  bool ate = next.x == foodCell.x && next.y == foodCell.y;
  for (int i = 0; i < snakeLen - (ate ? 0 : 1); ++i) {
    if (snakeBody[i].x == next.x && snakeBody[i].y == next.y) {
      snakeGameOver = true; beep(180, 250); return;
    }
  }
  if (ate && snakeLen < SNAKE_MAX) ++snakeLen;
  for (int i = snakeLen - 1; i > 0; --i) snakeBody[i] = snakeBody[i - 1];
  snakeBody[0] = next;
  if (ate) { ++snakeScore; spawnFood(); beep(1100, 35); }
}

void drawSettings() {
  drawHeader("CONFIGURACOES");
  oled.setCursor(0, 14); oled.printf("Contraste: %u (UP/DOWN)", contrast);
  oled.setCursor(0, 25); oled.printf("Volume: %u%% (LEFT/RIGHT)", volume);
  oled.setCursor(0, 36); oled.printf("Som: %s (SPACE)", soundEnabled ? "Ligado" : "Desligado");
  oled.setCursor(0, 47); oled.printf("Wi-Fi: %s (ENTER)", wifiEnabled ? "Ligado" : "Desligado");
  oled.setCursor(0, 57); oled.print("ESC salva e volta");
}

void drawSystem() {
  drawHeader("SISTEMA");
  oled.setCursor(0, 13); oled.printf("Chip: ESP32-S3");
  oled.setCursor(0, 23); oled.printf("CPU: %u MHz", getCpuFrequencyMhz());
  oled.setCursor(0, 33); oled.printf("Heap livre: %u", ESP.getFreeHeap());
  oled.setCursor(0, 43); oled.printf("Flash: %u MB", ESP.getFlashChipSize() / (1024 * 1024));
  oled.setCursor(0, 53); oled.printf("PSRAM: %u KB", ESP.getPsramSize() / 1024);
}

void drawMessage() {
  drawHeader("MENSAGEM WEB");
  oled.setCursor(0, 20);
  oled.setTextWrap(true);
  oled.print(webMessage);
  oled.setTextWrap(false);
  oled.setCursor(0, 56); oled.print("ENTER/ESC volta");
}

void renderScreen() {
  oled.clearDisplay();
  switch (screenNow) {
    case SCR_MENU: drawMenu(); break;
    case SCR_CLOCK: drawClock(); break;
    case SCR_CALENDAR: drawCalendar(); break;
    case SCR_SET_TIME: drawSetTime(); break;
    case SCR_STOPWATCH: drawStopwatch(); break;
    case SCR_TIMER: drawTimer(); break;
    case SCR_SNAKE: drawSnake(); break;
    case SCR_SETTINGS: drawSettings(); break;
    case SCR_SYSTEM: drawSystem(); break;
    case SCR_MESSAGE: drawMessage(); break;
  }
  oled.display();
}

// ---------------- Setup / loop ----------------
void setup() {
  Serial.begin(115200);
  delay(200);
  randomSeed(esp_random());

  rgb.begin();
  rgb.setBrightness(40);
  setRgb(0, 0, 20);

  Wire.begin(PIN_SDA, PIN_SCL);
  if (!oled.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("ERRO: SSD1306 nao encontrado.");
    setRgb(80, 0, 0);
    while (true) delay(1000);
  }
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.display();
  oled.ssd1306_command(SSD1306_SETCONTRAST);
  oled.ssd1306_command(contrast);

  if (!rtc.begin()) {
    Serial.println("AVISO: DS3231 nao encontrado; relogio indisponivel.");
  } else if (rtc.lostPower()) {
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }

  loadSettings();

  // MAX98357A I2S output
  i2s.setPins(PIN_I2S_BCLK, PIN_I2S_WS, PIN_I2S_DOUT);
  if (!i2s.begin(I2S_MODE_STD, 22050, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO)) {
    Serial.println("AVISO: falha ao iniciar I2S.");
  }

  setupKeyboard();
  if (wifiEnabled) startWiFi();

  lastActivity = millis();
  setRgb(0, 12, 0);
  renderScreen();
  Serial.println("ESP32Pocket v1.6 iniciado.");
  Serial.printf("Wi-Fi AP: %s | senha: %s\n", apName.c_str(), apPassword.c_str());
}

void loop() {
  pollKeyboard();
  if (webReady) server.handleClient();

  if (timerRunning && millis() - timerStartedAt >= timerDurationMs) {
    timerRunning = false;
    timerPaused = false;
    timerExpired = true;
    setRgb(60, 0, 0);
    beep(1400, 180);
    beep(1000, 180);
  }

  if (timerExpired) {
    static uint32_t lastAlarm = 0;
    if (millis() - lastAlarm > 1200) {
      lastAlarm = millis();
      setRgb((millis() / 300) % 2 ? 70 : 0, 0, 0);
      beep(1200, 90);
    }
  } else if (screenNow == SCR_SNAKE) {
    updateSnake();
  }

  if (screenTimeoutSec > 0 && screenNow != SCR_TIMER && !displaySleeping &&
      millis() - lastActivity > uint32_t(screenTimeoutSec) * 1000UL) {
    displaySleeping = true;
    oled.ssd1306_command(SSD1306_DISPLAYOFF);
  }

  if (!displaySleeping && millis() - lastFrame >= 100) {
    lastFrame = millis();
    renderScreen();
  }

  delay(2);
}