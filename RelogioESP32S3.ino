#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Arduino_GFX_Library.h>
#include <Wire.h>
#include <math.h>
#include <time.h>
#include "secrets.h"

const int DISPLAY_WIDTH = 320;
const int DISPLAY_HEIGHT = 480;
const int BACKLIGHT_PIN = 1;
const int TOUCH_SDA_PIN = 4;
const int TOUCH_SCL_PIN = 8;
const uint8_t TOUCH_ADDRESS = 0x3B;

Arduino_DataBus* displayBus = new Arduino_ESP32QSPI(45, 47, 21, 48, 40, 39);
Arduino_GFX* displayPanel = new Arduino_AXS15231B(displayBus, GFX_NOT_DEFINED, 0, false, DISPLAY_WIDTH, DISPLAY_HEIGHT);
Arduino_Canvas* display = new Arduino_Canvas(DISPLAY_WIDTH, DISPLAY_HEIGHT, displayPanel, 0, 0, 0);

const char* WIFI_SSID_1 = SECRET_WIFI_SSID_1;
const char* WIFI_PASS_1 = SECRET_WIFI_PASS_1;
const char* WIFI_SSID_2 = SECRET_WIFI_SSID_2;
const char* WIFI_PASS_2 = SECRET_WIFI_PASS_2;

// Altere para as coordenadas da sua cidade.
const float WEATHER_LATITUDE = -23.5505;
const float WEATHER_LONGITUDE = -46.6333;

const uint16_t COLOR_BG = 0x0841;
const uint16_t COLOR_PANEL = 0x10A3;
const uint16_t COLOR_WHITE = 0xFFFF;
const uint16_t COLOR_MUTED = 0x9CF3;
const uint16_t COLOR_MINT = 0x0539;
const uint16_t COLOR_FRAME_END = 0x0A8E;
const uint16_t COLOR_YELLOW = 0xFEA0;
const uint16_t COLOR_CORAL = 0xF2A6;

enum ClockFrameMode : uint8_t {
  FRAME_AROUND_TIME,
  FRAME_AROUND_SCREEN
};

const ClockFrameMode CLOCK_FRAME_MODE = FRAME_AROUND_SCREEN;

struct WeatherData {
  float current = NAN;
  float minimum = NAN;
  float maximum = NAN;
  int rainProbability = -1;
  int code = -1;
  bool valid = false;
};

WeatherData weather;
int activePage = 0;
int lastClockMinute = -1;
unsigned long lastFramePaintMs = 0;
float lastFrameProgress = 0.0f;
unsigned long lastWeatherUpdate = 0;
const unsigned long WEATHER_INTERVAL_MS = 5UL * 60UL * 1000UL;

bool touchIsDown = false;
uint8_t touchReleaseReads = 0;
int touchStartX = 0;
int touchStartY = 0;
int touchLastX = 0;
int touchLastY = 0;

const char* weekdays[] = {"DOM", "SEG", "TER", "QUA", "QUI", "SEX", "SAB"};

void connectToKnownNetworks() {
  const char* ssids[] = {WIFI_SSID_1, WIFI_SSID_2};
  const char* passwords[] = {WIFI_PASS_1, WIFI_PASS_2};

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  for (int network = 0; network < 2 && WiFi.status() != WL_CONNECTED; network++) {
    WiFi.begin(ssids[network], passwords[network]);
    unsigned long startedAt = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startedAt < 12000) {
      delay(250);
    }
  }
}

void syncClock() {
  configTzTime("BRT3", "pool.ntp.org", "time.google.com");
}

void updateWeather() {
  if (WiFi.status() != WL_CONNECTED) return;

  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  String url = "https://api.open-meteo.com/v1/forecast?latitude=";
  url += String(WEATHER_LATITUDE, 4);
  url += "&longitude=";
  url += String(WEATHER_LONGITUDE, 4);
  url += "&current=temperature_2m,weather_code&daily=temperature_2m_max,temperature_2m_min,precipitation_probability_max&forecast_days=1&timezone=auto";

  if (!http.begin(client, url)) return;
  int status = http.GET();
  if (status == HTTP_CODE_OK) {
    DynamicJsonDocument document(4096);
    DeserializationError error = deserializeJson(document, http.getString());
    if (!error) {
      weather.current = document["current"]["temperature_2m"] | NAN;
      weather.code = document["current"]["weather_code"] | -1;
      weather.maximum = document["daily"]["temperature_2m_max"][0] | NAN;
      weather.minimum = document["daily"]["temperature_2m_min"][0] | NAN;
      weather.rainProbability = document["daily"]["precipitation_probability_max"][0] | -1;
      weather.valid = !isnan(weather.current);
    }
  }
  http.end();
  lastWeatherUpdate = millis();
}

void drawTextCentered(const String& text, int x, int y, uint8_t size, uint16_t color) {
  display->setTextSize(size);
  display->setTextColor(color);
  int16_t boundsX;
  int16_t boundsY;
  uint16_t boundsWidth;
  uint16_t boundsHeight;
  display->getTextBounds(text.c_str(), 0, 0, &boundsX, &boundsY, &boundsWidth, &boundsHeight);
  display->setCursor(x - boundsWidth / 2 - boundsX, y - boundsHeight / 2 - boundsY);
  display->print(text);
}

void drawFrameBase(uint16_t color) {
  int x = CLOCK_FRAME_MODE == FRAME_AROUND_TIME ? 18 : 3;
  int y = CLOCK_FRAME_MODE == FRAME_AROUND_TIME ? 62 : 3;
  int width = CLOCK_FRAME_MODE == FRAME_AROUND_TIME ? 444 : display->width() - 6;
  int height = CLOCK_FRAME_MODE == FRAME_AROUND_TIME ? 138 : display->height() - 6;
  const int thickness = 6;
  const int radius = 20;
  for (int inset = 0; inset < thickness; inset++) {
    display->drawRoundRect(x + inset, y + inset, width - inset * 2, height - inset * 2, radius - inset, color);
  }
}

void getFrameGeometry(int& left, int& top, int& right, int& bottom, float& radius) {
  const int frameX = CLOCK_FRAME_MODE == FRAME_AROUND_TIME ? 18 : 3;
  const int frameY = CLOCK_FRAME_MODE == FRAME_AROUND_TIME ? 62 : 3;
  const int frameWidth = CLOCK_FRAME_MODE == FRAME_AROUND_TIME ? 444 : display->width() - 6;
  const int frameHeight = CLOCK_FRAME_MODE == FRAME_AROUND_TIME ? 138 : display->height() - 6;
  const int thickness = 6;
  left = frameX + thickness / 2;
  top = frameY + thickness / 2;
  right = frameX + frameWidth - thickness / 2;
  bottom = frameY + frameHeight - thickness / 2;
  radius = 20.0f - thickness / 2.0f;
}

void getFramePoint(float distance, float topLength, float sideLength, float cornerLength, int left, int top, int right, int bottom, float radius, int& pointX, int& pointY) {
  float arc = cornerLength;
  float angle;
  if (distance < topLength) {
    pointX = left + radius + int(distance);
    pointY = top;
  } else if ((distance -= topLength) < arc) {
    angle = -static_cast<float>(M_PI) / 2.0f + distance / radius;
    pointX = int(right - radius + radius * cosf(angle));
    pointY = int(top + radius + radius * sinf(angle));
  } else if ((distance -= arc) < sideLength) {
    pointX = right;
    pointY = top + int(radius + distance);
  } else if ((distance -= sideLength) < arc) {
    angle = distance / radius;
    pointX = int(right - radius + radius * cosf(angle));
    pointY = int(bottom - radius + radius * sinf(angle));
  } else if ((distance -= arc) < topLength) {
    pointX = right - int(radius + distance);
    pointY = bottom;
  } else if ((distance -= topLength) < arc) {
    angle = static_cast<float>(M_PI) / 2.0f + distance / radius;
    pointX = int(left + radius + radius * cosf(angle));
    pointY = int(bottom - radius + radius * sinf(angle));
  } else if ((distance -= arc) < sideLength) {
    pointX = left;
    pointY = bottom - int(radius + distance);
  } else {
    distance -= sideLength;
    angle = static_cast<float>(M_PI) + distance / radius;
    pointX = int(left + radius + radius * cosf(angle));
    pointY = int(top + radius + radius * sinf(angle));
  }
}

void drawFrameTrailRange(uint16_t color, float fromProgress, float toProgress) {
  int left;
  int top;
  int right;
  int bottom;
  float radius;
  getFrameGeometry(left, top, right, bottom, radius);

  const float topLength = right - left - 2.0f * radius;
  const float sideLength = bottom - top - 2.0f * radius;
  const float cornerLength = static_cast<float>(M_PI) * radius / 2.0f;
  const float perimeter = 2.0f * (topLength + sideLength) + 4.0f * cornerLength;
  float startDistance = constrain(fromProgress, 0.0f, 1.0f) * perimeter;
  float endDistance = constrain(toProgress, 0.0f, 1.0f) * perimeter;
  int steps = max(1, int(ceilf((endDistance - startDistance) / 2.0f)));
  int previousX;
  int previousY;
  getFramePoint(startDistance, topLength, sideLength, cornerLength, left, top, right, bottom, radius, previousX, previousY);
  display->fillCircle(previousX, previousY, 3, color);

  for (int step = 1; step <= steps; step++) {
    float distance = startDistance + (endDistance - startDistance) * step / steps;
    int pointX;
    int pointY;
    getFramePoint(distance, topLength, sideLength, cornerLength, left, top, right, bottom, radius, pointX, pointY);
    display->drawLine(previousX, previousY, pointX, pointY, color);
    display->fillCircle(pointX, pointY, 3, color);
    previousX = pointX;
    previousY = pointY;
  }
}

float getMinuteProgress(const tm& now) {
  timeval clockTime;
  gettimeofday(&clockTime, nullptr);
  return (now.tm_sec + clockTime.tv_usec / 1000000.0f) / 60.0f;
}

void drawClockText(const String& text, int centerX, int centerY, uint8_t size) {
  display->setTextSize(size);
  display->setTextColor(COLOR_WHITE);
  int16_t boundsX;
  int16_t boundsY;
  uint16_t boundsWidth;
  uint16_t boundsHeight;
  display->getTextBounds(text.c_str(), 0, 0, &boundsX, &boundsY, &boundsWidth, &boundsHeight);
  int renderedWidth = boundsWidth + 2;
  int textX = centerX - renderedWidth / 2 - boundsX;
  int textY = centerY - boundsHeight / 2 - boundsY;
  display->setCursor(textX, textY);
  display->print(text);
  display->setCursor(textX + 2, textY);
  display->print(text);
}

void drawTextAt(const String& text, int x, int y, uint8_t size, uint16_t color) {
  display->setTextSize(size);
  display->setTextColor(color);
  display->setCursor(x, y);
  display->print(text);
}

void drawWifiIndicator(int x, int y) {
  int rssi = WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : -100;
  int bars = rssi > -55 ? 4 : rssi > -67 ? 3 : rssi > -78 ? 2 : rssi > -90 ? 1 : 0;
  for (int bar = 0; bar < 4; bar++) {
    int height = 4 + bar * 3;
    uint16_t color = bar < bars ? COLOR_MINT : COLOR_PANEL;
    display->fillRoundRect(x + bar * 7, y + 13 - height, 5, height, 2, color);
  }
}

void drawWifiIcon(int x, int y) {
  display->drawCircle(x + 14, y + 13, 12, COLOR_MINT);
  display->drawCircle(x + 14, y + 13, 7, COLOR_MINT);
  display->fillCircle(x + 14, y + 13, 2, COLOR_MINT);
  drawWifiIndicator(x + 28, y + 1);
}

void drawDetailHeader(const char* title) {
  display->fillRect(0, 0, display->width(), 54, COLOR_PANEL);
  display->drawLine(16, 27, 38, 27, COLOR_MINT);
  display->drawLine(16, 27, 25, 18, COLOR_MINT);
  display->drawLine(16, 27, 25, 36, COLOR_MINT);
  drawTextAt(title, 54, 18, 2, COLOR_WHITE);
}

void drawHomeScreen() {
  display->fillScreen(COLOR_BG);
  drawWifiIcon(20, display->height() - 60);
  display->drawLine(24, 238, display->width() - 24, 238, COLOR_PANEL);

  struct tm now;
  if (getLocalTime(&now, 20)) {
    lastClockMinute = now.tm_min;
    lastFramePaintMs = millis();
    bool darkenThisCycle = (now.tm_min % 2) == 0;
    uint16_t frameBaseColor = darkenThisCycle ? COLOR_MINT : COLOR_FRAME_END;
    uint16_t frameTrailColor = darkenThisCycle ? COLOR_FRAME_END : COLOR_MINT;
    float frameProgress = getMinuteProgress(now);
    drawFrameBase(frameBaseColor);
    drawFrameTrailRange(frameTrailColor, 0.0f, frameProgress);
    lastFrameProgress = frameProgress;
    char timeText[6];
    snprintf(timeText, sizeof(timeText), "%02d:%02d", now.tm_hour, now.tm_min);
    drawClockText(timeText, display->width() / 2, 132, 14);

    char dateText[24];
    snprintf(dateText, sizeof(dateText), "%s - %02d/%02d/%04d", weekdays[now.tm_wday], now.tm_mday, now.tm_mon + 1, now.tm_year + 1900);
    drawTextCentered(dateText, display->width() / 2, 218, 4, COLOR_MINT);
  } else {
    drawTextCentered("Sincronizando horario...", display->width() / 2, 132, 2, COLOR_MUTED);
  }

  if (weather.valid) {
    drawWeatherIcon(weather.code, display->width() - 124, 278);
    drawTextAt(String(weather.current, 0) + " C", display->width() - 96, 263, 3, COLOR_WHITE);
    drawTextAt("SAO PAULO", 82, display->height() - 41, 1, COLOR_MUTED);
    drawTextAt("CLIMA", display->width() - 96, 294, 1, COLOR_MUTED);
  } else {
    drawTextAt("-- C", display->width() - 96, 263, 3, COLOR_MUTED);
    drawTextAt("SAO PAULO", 82, display->height() - 41, 1, COLOR_MUTED);
    drawTextAt("CLIMA", display->width() - 96, 294, 1, COLOR_MUTED);
  }
}

void drawWeatherIcon(int code, int x, int y) {
  uint16_t iconColor = COLOR_YELLOW;
  if (code >= 51 && code <= 67) iconColor = COLOR_MINT;
  if (code >= 71 && code <= 86) iconColor = COLOR_WHITE;
  if (code >= 95) iconColor = COLOR_CORAL;
  display->fillCircle(x, y, 15, iconColor);
  if (code >= 1 && code <= 3) {
    display->fillCircle(x + 10, y + 8, 10, COLOR_BG);
    display->fillCircle(x + 20, y + 7, 8, COLOR_BG);
    display->fillRoundRect(x + 2, y + 7, 26, 10, 5, COLOR_MUTED);
  } else if (code >= 51) {
    display->drawLine(x - 8, y + 20, x - 11, y + 27, COLOR_MINT);
    display->drawLine(x, y + 20, x - 3, y + 27, COLOR_MINT);
    display->drawLine(x + 8, y + 20, x + 5, y + 27, COLOR_MINT);
  }
}

const char* weatherDescription(int code) {
  if (code == 0) return "Céu limpo";
  if (code <= 3) return "Parcialmente nublado";
  if (code == 45 || code == 48) return "Neblina";
  if (code <= 57) return "Garoa";
  if (code <= 67) return "Chuva";
  if (code <= 77) return "Neve";
  if (code <= 82) return "Pancadas de chuva";
  if (code <= 86) return "Neve";
  if (code >= 95) return "Tempestade";
  return "Condicao atual";
}

void drawWeatherPage() {
  drawDetailHeader("CLIMA DE HOJE");
  if (!weather.valid) {
    drawTextCentered(WiFi.status() == WL_CONNECTED ? "Aguardando previsao..." : "Sem conexao Wi-Fi", display->width() / 2, 184, 2, COLOR_MUTED);
    return;
  }

  drawWeatherIcon(weather.code, 115, 144);
  drawTextAt(String(weather.current, 1) + " C", 165, 114, 6, COLOR_WHITE);
  drawTextAt(weatherDescription(weather.code), 168, 183, 2, COLOR_MUTED);

  int rowY = 234;
  display->fillRoundRect(18, rowY, display->width() - 36, 68, 7, COLOR_PANEL);
  drawTextCentered("MINIMA", 94, rowY + 17, 1, COLOR_MUTED);
  drawTextCentered("MAXIMA", 240, rowY + 17, 1, COLOR_MUTED);
  drawTextCentered("CHUVA", 386, rowY + 17, 1, COLOR_MUTED);
  drawTextCentered(String(weather.minimum, 0) + " C", 94, rowY + 46, 2, COLOR_WHITE);
  drawTextCentered(String(weather.maximum, 0) + " C", 240, rowY + 46, 2, COLOR_WHITE);
  String rain = weather.rainProbability >= 0 ? String(weather.rainProbability) + "%" : "--";
  drawTextCentered(rain, 386, rowY + 46, 2, COLOR_WHITE);
}

void drawWifiPage() {
  drawDetailHeader("WI-FI");
  drawTextAt("REDE CONECTADA", 24, 83, 1, COLOR_MUTED);
  drawTextAt(WiFi.status() == WL_CONNECTED ? WiFi.SSID() : "Desconectado", 24, 105, 3, COLOR_WHITE);
  drawTextAt("ENDERECO IP", 24, 167, 1, COLOR_MUTED);
  drawTextAt("SINAL", 268, 167, 1, COLOR_MUTED);
  drawTextAt(WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : "--", 24, 188, 2, COLOR_WHITE);
  drawTextAt(WiFi.status() == WL_CONNECTED ? String(WiFi.RSSI()) + " dBm" : "--", 268, 188, 2, COLOR_WHITE);
  drawTextAt("GATEWAY", 24, 239, 1, COLOR_MUTED);
  drawTextAt(WiFi.status() == WL_CONNECTED ? WiFi.gatewayIP().toString() : "--", 24, 260, 2, COLOR_WHITE);
  drawTextAt(WiFi.status() == WL_CONNECTED ? "CONECTADO" : "TENTANDO RECONECTAR", 268, 260, 1, COLOR_MINT);
}

void drawPage() {
  display->fillScreen(COLOR_BG);
  if (activePage == 0) drawHomeScreen();
  if (activePage == 1) drawWifiPage();
  if (activePage == 2) drawWeatherPage();
  display->flush();
}

bool readTouch(int& x, int& y) {
  const uint8_t command[8] = {0xB5, 0xAB, 0xA5, 0x5A, 0, 0, 0, 8};
  uint8_t response[8];
  Wire.beginTransmission(TOUCH_ADDRESS);
  Wire.write(command, sizeof(command));
  if (Wire.endTransmission() != 0 || Wire.requestFrom(TOUCH_ADDRESS, (uint8_t)sizeof(response)) != sizeof(response)) return false;
  for (uint8_t index = 0; index < sizeof(response); index++) response[index] = Wire.read();
  if (response[1] == 0 || response[1] > 4) return false;
  int rawX = ((response[2] & 0x0F) << 8) | response[3];
  int rawY = ((response[4] & 0x0F) << 8) | response[5];
  x = DISPLAY_HEIGHT - 1 - rawY;
  y = rawX;
  return x >= 0 && x < display->width() && y >= 0 && y < display->height();
}

void handleTouch() {
  int x;
  int y;
  bool pressed = readTouch(x, y);

  if (pressed) {
    if (!touchIsDown) {
      touchStartX = x;
      touchStartY = y;
    }
    touchLastX = x;
    touchLastY = y;
    touchReleaseReads = 0;
    touchIsDown = true;
    return;
  }

  if (!touchIsDown) return;
  if (++touchReleaseReads < 6) return;
  touchIsDown = false;

  int horizontalDistance = touchLastX - touchStartX;
  int verticalDistance = abs(touchLastY - touchStartY);
  int previousPage = activePage;
  if (abs(horizontalDistance) < 35 && verticalDistance < 35) {
    if (activePage == 0) {
      if (touchStartX < 82 && touchStartY >= display->height() - 70) activePage = 1;
      else if (touchStartX >= display->width() / 2 + 35 && touchStartY >= 238) activePage = 2;
    } else if (touchStartX < 64 && touchStartY < 58) {
      activePage = 0;
    }
  } else if (activePage != 0 && horizontalDistance > 85 && verticalDistance < 70) {
    activePage = 0;
  }

  if (activePage != previousPage) drawPage();
}

void setup() {
  Serial.begin(115200);
  pinMode(BACKLIGHT_PIN, OUTPUT);
  digitalWrite(BACKLIGHT_PIN, HIGH);
  if (!display->begin(40000000)) {
    Serial.println("Falha ao iniciar o display AXS15231B.");
    while (true) delay(1000);
  }
  display->setRotation(1);
  Wire.begin(TOUCH_SDA_PIN, TOUCH_SCL_PIN);
  Wire.setClock(400000);
  display->fillScreen(COLOR_BG);
  connectToKnownNetworks();
  if (WiFi.status() == WL_CONNECTED) {
    syncClock();
    updateWeather();
  }
  drawPage();
}

void loop() {
  handleTouch();

  if (WiFi.status() == WL_CONNECTED && millis() - lastWeatherUpdate >= WEATHER_INTERVAL_MS) {
    updateWeather();
    if (activePage == 0 || activePage == 2) drawPage();
  }
  if (WiFi.status() != WL_CONNECTED) {
    connectToKnownNetworks();
    if (WiFi.status() == WL_CONNECTED) {
      syncClock();
      updateWeather();
      drawPage();
    }
  }

  if (activePage == 0) {
    struct tm now;
    if (getLocalTime(&now, 0)) {
      if (now.tm_min != lastClockMinute) {
        drawPage();
      } else if (millis() - lastFramePaintMs >= 100) {
        bool darkenThisCycle = (now.tm_min % 2) == 0;
        uint16_t frameTrailColor = darkenThisCycle ? COLOR_FRAME_END : COLOR_MINT;
        float frameProgress = getMinuteProgress(now);
        drawFrameTrailRange(frameTrailColor, lastFrameProgress, frameProgress);
        lastFrameProgress = frameProgress;
        display->flush();
        lastFramePaintMs = millis();
      }
    }
  }
  delay(20);
}
