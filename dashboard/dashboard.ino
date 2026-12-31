#include <TFT_eSPI.h>
#include <SPI.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <time.h>
#include <math.h>

// =================================================
// RAAFI DASHBOARD
// ESP32 + TFT ST7796 + XPT2046
// LANDSCAPE 480 x 320
// =================================================

TFT_eSPI tft = TFT_eSPI();

// =================================================
// WIFI CONFIGURATION
// =================================================

const char* WIFI_SSID = "Workshop Tazaka";
const char* WIFI_PASS = "tytomulyono2020";

const long GMT_OFFSET = 7 * 3600;
const int DAYLIGHT_OFFSET = 0;

// =================================================
// WEATHER LOCATION
// Bandung Barat - perkiraan koordinat Ngamprah
// =================================================

#define WEATHER_LAT -6.84
#define WEATHER_LON 107.49

// =================================================
// COLORS
// =================================================

#define BG       0x0841
#define PANEL    0x10A3
#define BLUE     0x35BF
#define CYAN     0x5DFF
#define PURPLE   0xA33F
#define WHITE    0xFFFF
#define GREY     0x9CF3
#define GREEN    0x47E9
#define RED      0xF986
#define ORANGE   0xFD20
#define BLACK    0x0000

#define SW 480
#define SH 320

// =================================================
// PAGE MANAGEMENT
// =================================================

enum Page {
  HOME,
  MENU,
  CLOCK_PAGE,
  CALCULATOR,
  FAN_PAGE,
  WEATHER_PAGE
};

Page currentPage = HOME;

// =================================================
// RELAY
// =================================================

#define FAN_RELAY_PIN 22
#define LAMP_RELAY_PIN 21

// Modul relay umumnya aktif LOW, ubah ke HIGH jika modul aktif HIGH
#define RELAY_ON  LOW
#define RELAY_OFF HIGH

bool fanState = false;
bool lampState = false;

// =================================================
// CALCULATOR VARIABLES
// =================================================

String calcInput = "0";
float firstNumber = 0;
char operation = 0;
bool newNumber = true;

// =================================================
// WEATHER VARIABLES
// =================================================

float weatherTemp = 0;
float weatherFeels = 0;
float weatherWind = 0;

int weatherHumidity = 0;
int weatherCode = 0;

float dailyMax[3];
float dailyMin[3];
int dailyRain[3];

String dailyDate[3];

bool weatherLoaded = false;

// =================================================
// TOUCH CALIBRATION
// =================================================

uint16_t touchCalData[5];

// =================================================
// GENERAL HELPER
// =================================================

void centerText(
  String text,
  int x,
  int y,
  int font,
  uint16_t color
) {
  tft.setTextColor(color, BG);
  tft.drawCentreString(text, x, y, font);
}

void drawHeader(String title) {

  tft.fillRect(0, 0, SW, 48, PANEL);

  tft.setTextColor(CYAN, PANEL);
  tft.drawString("RAAFI OS", 18, 15, 2);

  tft.setTextColor(WHITE, PANEL);
  tft.drawRightString(title, 460, 15, 2);

  tft.drawFastHLine(0, 48, SW, BLUE);
}

void drawBackButton() {

  tft.fillRoundRect(
    15, 280, 100, 32, 8, PANEL
  );

  tft.drawRoundRect(
    15, 280, 100, 32, 8, BLUE
  );

  tft.setTextColor(WHITE, PANEL);
  tft.drawCentreString("< BACK", 65, 288, 2);
}

void drawBackground() {

  tft.fillScreen(BG);

  for (int i = 0; i < 8; i++) {

    tft.drawCircle(
      400,
      160,
      35 + i * 22,
      (i % 2 == 0) ? BLUE : PURPLE
    );
  }
}

// =================================================
// HOME SCREEN
// =================================================

void showHome() {

  currentPage = HOME;

  drawBackground();

  tft.fillRoundRect(
    25, 35, 430, 245, 18, BG
  );

  tft.drawRoundRect(
    25, 35, 430, 245, 18, BLUE
  );

  centerText(
    "WELCOME TO",
    240, 85, 2, GREY
  );

  tft.setTextColor(CYAN, BG);

  tft.drawCentreString(
    "RAAFI",
    240, 120, 7
  );

  tft.drawFastHLine(
    145, 190, 190, PURPLE
  );

  centerText(
    "PERSONAL SMART DASHBOARD",
    240, 210, 2, WHITE
  );

  centerText(
    "SWIPE UP TO CONTINUE",
    240, 250, 2, CYAN
  );

  tft.fillCircle(215, 290, 3, CYAN);
  tft.fillCircle(240, 290, 3, CYAN);
  tft.fillCircle(265, 290, 3, CYAN);
}

// =================================================
// MENU CARD
// =================================================

void drawMenuCard(
  int x,
  int y,
  int w,
  int h,
  String title,
  String subtitle,
  uint16_t color,
  int type
) {

  tft.fillRoundRect(
    x, y, w, h, 14, PANEL
  );

  tft.drawRoundRect(
    x, y, w, h, 14, color
  );

  int cx = x + w / 2;
  int cy = y + 42;

  // CLOCK ICON
  if (type == 0) {

    tft.drawCircle(cx, cy, 20, color);

    tft.drawLine(
      cx, cy,
      cx, cy - 15,
      color
    );

    tft.drawLine(
      cx, cy,
      cx + 12, cy,
      color
    );
  }

  // CALCULATOR ICON
  if (type == 1) {

    tft.drawRoundRect(
      cx - 18, cy - 19,
      36, 38, 5, color
    );

    tft.drawCentreString(
      "123", cx, cy - 8, 2
    );
  }

  // FAN ICON
  if (type == 2) {

    tft.drawCircle(cx, cy, 20, color);

    for (int a = 0; a < 360; a += 120) {

      float r = a * PI / 180.0;

      tft.drawLine(
        cx, cy,
        cx + cos(r) * 15,
        cy + sin(r) * 15,
        color
      );
    }
  }

  // WEATHER ICON
  if (type == 3) {

    tft.drawCircle(
      cx - 8, cy + 2, 12, color
    );

    tft.drawCircle(
      cx + 8, cy + 2, 12, color
    );

    tft.drawLine(
      cx - 18, cy + 12,
      cx + 18, cy + 12,
      color
    );

    tft.drawLine(
      cx - 8, cy + 20,
      cx - 8, cy + 27,
      color
    );

    tft.drawLine(
      cx + 8, cy + 20,
      cx + 8, cy + 27,
      color
    );
  }

  tft.setTextColor(WHITE, PANEL);

  tft.drawCentreString(
    title, cx, y + 78, 2
  );

  tft.setTextColor(GREY, PANEL);

  tft.drawCentreString(
    subtitle, cx, y + 105, 1
  );
}

// =================================================
// MAIN MENU
// =================================================

void showMenu() {

  currentPage = MENU;

  tft.fillScreen(BG);

  drawHeader("MAIN MENU");

  centerText(
    "SELECT APPLICATION",
    240, 65, 2, GREY
  );

  drawMenuCard(
    8, 100, 108, 155,
    "CLOCK", "Digital Clock",
    CYAN, 0
  );

  drawMenuCard(
    128, 100, 108, 155,
    "CALC", "Calculator",
    PURPLE, 1
  );

  drawMenuCard(
    248, 100, 108, 155,
    "DEVICE", "Fan & Lamp",
    GREEN, 2
  );

  drawMenuCard(
    368, 100, 108, 155,
    "WEATHER", "Forecast",
    ORANGE, 3
  );

  centerText(
    "RAAFI DASHBOARD",
    240, 285, 1, GREY
  );
}

// =================================================
// CLOCK PAGE
// =================================================

void showClock() {

  currentPage = CLOCK_PAGE;

  tft.fillScreen(BG);

  drawHeader("DIGITAL CLOCK");

  centerText(
    "CURRENT TIME - WIB",
    240, 75, 2, GREY
  );

  drawBackButton();
}

void updateClock() {

  if (currentPage != CLOCK_PAGE) return;

  static unsigned long lastUpdate = 0;

  if (millis() - lastUpdate < 500) return;

  lastUpdate = millis();

  struct tm timeInfo;

  tft.fillRect(
    35, 105, 410, 120, BG
  );

  if (getLocalTime(&timeInfo, 10)) {

    char timeString[20];
    char dateString[50];

    strftime(
      timeString,
      sizeof(timeString),
      "%H:%M:%S",
      &timeInfo
    );

    strftime(
      dateString,
      sizeof(dateString),
      "%A, %d %B %Y",
      &timeInfo
    );

    tft.setTextColor(CYAN, BG);

    tft.drawCentreString(
      timeString, 240, 115, 7
    );

    tft.setTextColor(WHITE, BG);

    tft.drawCentreString(
      dateString, 240, 195, 2
    );

  } else {

    centerText(
      "WAITING FOR WIFI TIME",
      240, 145, 2, ORANGE
    );

    centerText(
      "CHECK WIFI CONNECTION",
      240, 180, 2, GREY
    );
  }
}

// =================================================
// CALCULATOR
// =================================================

String keys[16] = {
  "7", "8", "9", "/",
  "4", "5", "6", "*",
  "1", "2", "3", "-",
  "C", "0", "=", "+"
};

void calculatorButton(
  int x,
  int y,
  String label
) {

  uint16_t color = PANEL;

  if (label == "=") color = BLUE;
  if (label == "C") color = RED;

  tft.fillRoundRect(
    x, y, 65, 35, 7, color
  );

  tft.drawRoundRect(
    x, y, 65, 35, 7, CYAN
  );

  tft.setTextColor(WHITE, color);

  tft.drawCentreString(
    label, x + 32, y + 8, 2
  );
}

void updateCalcDisplay() {

  tft.fillRect(
    25, 72, 430, 32, PANEL
  );

  tft.setTextColor(CYAN, PANEL);

  tft.drawRightString(
    calcInput, 445, 78, 4
  );
}

void showCalculator() {

  currentPage = CALCULATOR;

  tft.fillScreen(BG);

  drawHeader("CALCULATOR");

  tft.fillRoundRect(
    20, 60, 440, 55, 8, PANEL
  );

  tft.drawRoundRect(
    20, 60, 440, 55, 8, BLUE
  );

  int startX = 80;
  int startY = 125;

  for (int i = 0; i < 16; i++) {

    int col = i % 4;
    int row = i / 4;

    calculatorButton(
      startX + col * 75,
      startY + row * 38,
      keys[i]
    );
  }

  drawBackButton();

  updateCalcDisplay();
}

void calculateKey(String key) {

  if (key == "C") {

    calcInput = "0";

    firstNumber = 0;
    operation = 0;
    newNumber = true;
  }

  else if (key == "=") {

    if (operation != 0) {

      float secondNumber = calcInput.toFloat();
      float result = 0;

      switch (operation) {

        case '+':
          result = firstNumber + secondNumber;
          break;

        case '-':
          result = firstNumber - secondNumber;
          break;

        case '*':
          result = firstNumber * secondNumber;
          break;

        case '/':
          if (secondNumber != 0) {
            result = firstNumber / secondNumber;
          } else {
            calcInput = "ERROR";
            operation = 0;
            newNumber = true;
            updateCalcDisplay();
            return;
          }
          break;
      }

      calcInput = String(result, 4);

      while (
        calcInput.endsWith("0") &&
        calcInput.indexOf(".") >= 0
      ) {
        calcInput.remove(
          calcInput.length() - 1
        );
      }

      if (calcInput.endsWith(".")) {
        calcInput.remove(
          calcInput.length() - 1
        );
      }

      operation = 0;
      newNumber = true;
    }
  }

  else if (
    key == "+" ||
    key == "-" ||
    key == "*" ||
    key == "/"
  ) {

    firstNumber = calcInput.toFloat();

    operation = key[0];

    newNumber = true;
  }

  else {

    if (
      newNumber ||
      calcInput == "0" ||
      calcInput == "ERROR"
    ) {

      calcInput = key;

      newNumber = false;

    } else if (calcInput.length() < 12) {

      calcInput += key;
    }
  }

  updateCalcDisplay();
}

// =================================================
// DEVICE CONTROL (FAN & LAMP)
// =================================================

void setRelay(int pin, bool on) {

  digitalWrite(pin, on ? RELAY_ON : RELAY_OFF);
}

void setFan(bool on) {

  fanState = on;

  setRelay(FAN_RELAY_PIN, on);
}

void setLamp(bool on) {

  lampState = on;

  setRelay(LAMP_RELAY_PIN, on);
}

void drawDeviceRow(int y, String name, bool on) {

  tft.fillRoundRect(20, y, 225, 50, 10, PANEL);
  tft.drawRoundRect(20, y, 225, 50, 10, BLUE);

  tft.setTextColor(WHITE, PANEL);
  tft.drawString(name, 35, y + 17, 2);

  tft.setTextColor(on ? GREEN : GREY, PANEL);
  tft.drawRightString(on ? "ON" : "OFF", 230, y + 17, 2);

  tft.fillRoundRect(260, y, 95, 50, 10, on ? GREEN : PANEL);
  tft.fillRoundRect(365, y, 95, 50, 10, on ? PANEL : RED);

  tft.setTextColor(WHITE);

  tft.drawCentreString("ON", 307, y + 17, 2);
  tft.drawCentreString("OFF", 412, y + 17, 2);
}

void showFan() {

  currentPage = FAN_PAGE;

  tft.fillScreen(BG);

  drawHeader("DEVICE CONTROL");

  drawDeviceRow(85, "FAN", fanState);
  drawDeviceRow(160, "LAMP", lampState);

  drawBackButton();
}

// =================================================
// WEATHER DESCRIPTION
// =================================================

String weatherDescription(int code) {

  if (code == 0) return "Cerah";
  if (code <= 3) return "Berawan";
  if (code <= 48) return "Berkabut";
  if (code <= 57) return "Gerimis";
  if (code <= 67) return "Hujan";
  if (code <= 77) return "Salju";
  if (code <= 82) return "Hujan";
  if (code <= 86) return "Hujan salju";
  if (code <= 99) return "Badai petir";

  return "Tidak diketahui";
}

// =================================================
// FETCH WEATHER FROM OPEN-METEO
// =================================================

void fetchWeather() {

  weatherLoaded = false;

  if (WiFi.status() != WL_CONNECTED) {
    return;
  }

  WiFiClientSecure client;

  client.setInsecure();

  HTTPClient http;

  String url =
    "https://api.open-meteo.com/v1/forecast?"
    "latitude=-6.84&longitude=107.49"
    "&current=temperature_2m,relative_humidity_2m,"
    "apparent_temperature,weather_code,wind_speed_10m"
    "&daily=weather_code,temperature_2m_max,"
    "temperature_2m_min,precipitation_probability_max"
    "&timezone=Asia%2FBangkok"
    "&forecast_days=4";

  http.setTimeout(12000);

  if (!http.begin(client, url)) {
    return;
  }

  int response = http.GET();

  if (response == HTTP_CODE_OK) {

    DynamicJsonDocument doc(8192);

    DeserializationError error =
      deserializeJson(doc, http.getStream());

    if (!error) {

      JsonObject current = doc["current"];

      weatherTemp =
        current["temperature_2m"].as<float>();

      weatherFeels =
        current["apparent_temperature"].as<float>();

      weatherHumidity =
        current["relative_humidity_2m"].as<int>();

      weatherWind =
        current["wind_speed_10m"].as<float>();

      weatherCode =
        current["weather_code"].as<int>();

      JsonArray dates =
        doc["daily"]["time"];

      JsonArray maxTemp =
        doc["daily"]["temperature_2m_max"];

      JsonArray minTemp =
        doc["daily"]["temperature_2m_min"];

      JsonArray rain =
        doc["daily"]["precipitation_probability_max"];

      if (
        dates.size() >= 3 &&
        maxTemp.size() >= 3 &&
        minTemp.size() >= 3
      ) {

        for (int i = 0; i < 3; i++) {

          dailyDate[i] =
            dates[i].as<String>();

          dailyMax[i] =
            maxTemp[i].as<float>();

          dailyMin[i] =
            minTemp[i].as<float>();

          dailyRain[i] =
            rain[i].isNull()
            ? 0
            : rain[i].as<int>();
        }

        weatherLoaded = true;
      }
    }
  }

  http.end();
}

// =================================================
// WEATHER PAGE
// =================================================

void showWeather() {

  currentPage = WEATHER_PAGE;

  tft.fillScreen(BG);

  drawHeader("WEATHER");

  centerText(
    "BANDUNG BARAT",
    240, 57, 2, CYAN
  );

  centerText(
    "CURRENT WEATHER",
    240, 83, 1, GREY
  );

  centerText(
    "LOADING WEATHER...",
    240, 105, 2, ORANGE
  );

  fetchWeather();

  tft.fillRect(
    0, 75, SW, 205, BG
  );

  centerText(
    "BANDUNG BARAT",
    240, 57, 2, CYAN
  );

  tft.fillRoundRect(
    15, 85, 450, 130, 14, PANEL
  );

  tft.drawRoundRect(
    15, 85, 450, 130, 14, BLUE
  );

  if (weatherLoaded) {

    tft.setTextColor(CYAN, PANEL);

    tft.drawCentreString(
      String(weatherTemp, 1) + " C",
      125, 100, 7
    );

    tft.setTextColor(WHITE, PANEL);

    tft.drawCentreString(
      weatherDescription(weatherCode),
      125, 175, 2
    );

    tft.setTextColor(GREY, PANEL);

    tft.drawString(
      "Feels: " +
      String(weatherFeels, 1) + " C",
      255, 105, 2
    );

    tft.drawString(
      "Humidity: " +
      String(weatherHumidity) + "%",
      255, 137, 2
    );

    tft.drawString(
      "Wind: " +
      String(weatherWind, 1) + " km/h",
      255, 169, 2
    );

    centerText(
      "3 DAY FORECAST",
      240, 222, 2, CYAN
    );

    for (int i = 0; i < 3; i++) {

      int x = 15 + i * 155;

      tft.fillRoundRect(
        x, 247, 145, 30, 6, PANEL
      );

      tft.drawRoundRect(
        x, 247, 145, 30, 6, BLUE
      );

      // Date MM-DD
      String shortDate = dailyDate[i].substring(5);

      tft.setTextColor(WHITE, PANEL);

      tft.drawCentreString(
        shortDate,
        x + 72, 250, 1
      );

      tft.setTextColor(CYAN, PANEL);

      tft.drawCentreString(
        String(dailyMax[i], 0) + "/" +
        String(dailyMin[i], 0) + "C",
        x + 72, 264, 1
      );
    }

    centerText(
      "RAIN PROBABILITY (%)",
      240, 281, 1, GREY
    );

    for (int i = 0; i < 3; i++) {

      int x = 15 + i * 155;

      tft.setTextColor(ORANGE, BG);

      tft.drawCentreString(
        String(dailyRain[i]) + "%",
        x + 72, 294, 1
      );
    }

  } else {

    centerText(
      "WEATHER UNAVAILABLE",
      240, 140, 2, RED
    );

    centerText(
      "CHECK WIFI CONNECTION",
      240, 175, 2, GREY
    );
  }

  drawBackButton();
}

// =================================================
// TOUCH HANDLER
// =================================================

void handleTap(int x, int y) {

  // HOME
  if (currentPage == HOME) {

    return;
  }

  // MAIN MENU
  if (currentPage == MENU) {

    if (y >= 100 && y <= 255) {

      if (x >= 8 && x <= 116) {

        showClock();
      }

      else if (x >= 128 && x <= 236) {

        calcInput = "0";
        firstNumber = 0;
        operation = 0;
        newNumber = true;

        showCalculator();
      }

      else if (x >= 248 && x <= 356) {

        showFan();
      }

      else if (x >= 368 && x <= 476) {

        showWeather();
      }
    }

    return;
  }

  // BACK BUTTON
  if (x <= 120 && y >= 280) {

    showMenu();

    return;
  }

  // FAN & LAMP
  if (currentPage == FAN_PAGE) {

    if (x >= 260 && x <= 355) {

      if (y >= 85 && y <= 135) {

        setFan(true);

        showFan();
      }

      else if (y >= 160 && y <= 210) {

        setLamp(true);

        showFan();
      }
    }

    else if (x >= 365 && x <= 460) {

      if (y >= 85 && y <= 135) {

        setFan(false);

        showFan();
      }

      else if (y >= 160 && y <= 210) {

        setLamp(false);

        showFan();
      }
    }

    return;
  }

  // CALCULATOR
  if (currentPage == CALCULATOR) {

    int startX = 80;
    int startY = 125;

    for (int i = 0; i < 16; i++) {

      int bx = startX + (i % 4) * 75;
      int by = startY + (i / 4) * 38;

      if (
        x >= bx &&
        x <= bx + 65 &&
        y >= by &&
        y <= by + 35
      ) {

        calculateKey(keys[i]);

        return;
      }
    }
  }
}

// =================================================
// TOUCH PROCESSING
// =================================================

void processTouch() {

  uint16_t x, y;

  if (!tft.getTouch(&x, &y)) {
    return;
  }

  int startX = x;
  int startY = y;

  int endX = x;
  int endY = y;

  unsigned long startTime = millis();

  while (millis() - startTime < 700) {

    uint16_t tx, ty;

    if (tft.getTouch(&tx, &ty)) {

      endX = tx;
      endY = ty;

    } else {

      break;
    }

    delay(10);
  }

  int dx = endX - startX;
  int dy = endY - startY;

  // SWIPE UP FROM HOME
  if (
    currentPage == HOME &&
    dy < -50
  ) {

    showMenu();

    return;
  }

  // TAP DETECTION
  if (
    abs(dx) < 35 &&
    abs(dy) < 35
  ) {

    handleTap(startX, startY);
  }

  delay(120);
}

// =================================================
// SETUP
// =================================================

void setup() {

  Serial.begin(115200);

  // RELAY (mulai OFF)
  pinMode(FAN_RELAY_PIN, OUTPUT);
  pinMode(LAMP_RELAY_PIN, OUTPUT);
  setFan(false);
  setLamp(false);

  // Initialize TFT
  tft.init();

  // Landscape
  tft.setRotation(1);

  tft.fillScreen(BG);

  tft.setTextDatum(TL_DATUM);

  // TOUCH CALIBRATION
  centerText(
    "TOUCH CALIBRATION",
    240, 140, 2, CYAN
  );

  centerText(
    "Follow screen instructions",
    240, 175, 2, WHITE
  );

  tft.calibrateTouch(
    touchCalData,
    TFT_MAGENTA,
    TFT_BLACK,
    15
  );

  tft.setTouch(touchCalData);

  // WIFI CONNECTION
  if (strlen(WIFI_SSID) > 0) {

    WiFi.mode(WIFI_STA);

    WiFi.begin(
      WIFI_SSID,
      WIFI_PASS
    );

    unsigned long timeout = millis();

    while (
      WiFi.status() != WL_CONNECTED &&
      millis() - timeout < 12000
    ) {

      delay(250);

      Serial.print(".");
    }

    if (WiFi.status() == WL_CONNECTED) {

      Serial.println("\nWiFi Connected");

      configTime(
        GMT_OFFSET,
        DAYLIGHT_OFFSET,
        "pool.ntp.org",
        "time.google.com"
      );

    } else {

      Serial.println("\nWiFi Failed");
    }
  }

  // START HOME
  showHome();
}

// =================================================
// LOOP
// =================================================

void loop() {

  processTouch();

  updateClock();
}
