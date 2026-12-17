#include <SPI.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include <WiFi.h>
#include "esp_bt.h"

#define XPT2046_IRQ 36
#define XPT2046_MOSI 32
#define XPT2046_MISO 39
#define XPT2046_CLK 25
#define XPT2046_CS 33

SPIClass touchscreenSPI = SPIClass(VSPI);
XPT2046_Touchscreen ts(XPT2046_CS, XPT2046_IRQ);
TFT_eSPI tft = TFT_eSPI();

const String MASTER_PIN = "1234";
const unsigned long REVEAL_DURATION_MS = 15000;

struct Account {
  const char* category;
  const char* site;
  const char* username;
  const char* password;
};

Account vault[] = {
  {"Emails", "Gmail Personal", "example@gmail.com", "DEMO_PASS_01"},
  {"Emails", "Outlook Main", "example@outlook.com", "DEMO_PASS_02"},
  {"University", "Student Portal", "student_id_demo", "DEMO_PASS_03"},
  {"Tech", "GitHub", "your_username", "DEMO_PASS_04"}
};

const int TOTAL_ACCOUNTS = sizeof(vault) / sizeof(vault[0]);
const char* categories[] = {"Emails", "University", "Tech"};
const int TOTAL_CATS = 3;

enum ScreenState { SCREEN_PIN, SCREEN_CATEGORIES, SCREEN_ACCOUNTS, SCREEN_REVEAL };
ScreenState currentState = SCREEN_PIN;

String enteredPin = "";
int selectedCatIndex = -1;
int selectedAccountIndex = -1;
unsigned long revealStartTime = 0;
unsigned long lastTouchTime = 0;

void disableRadios() {
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  btStop();
  esp_bt_controller_disable();
}

void drawPinScreen(bool wrongPin = false) {
  tft.fillScreen(TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  tft.drawString("AIRKEY VAULT", 160, 22, 4);

  tft.fillRoundRect(40, 46, 240, 34, 6, TFT_DARKGREY);
  String masked = "";
  for (unsigned int i = 0; i < enteredPin.length(); i++) masked += "* ";
  tft.setTextColor(wrongPin ? TFT_RED : TFT_WHITE, TFT_DARKGREY);
  tft.drawString(wrongPin ? "WRONG PIN" : masked, 160, 63, 4);

  const char* keys[12] = {"1","2","3","4","5","6","7","8","9","CLR","0","OK"};
  int startX = 40, startY = 92, w = 74, h = 32, gapX = 9, gapY = 6;
  for (int i = 0; i < 12; i++) {
    int col = i % 3;
    int row = i / 3;
    int x = startX + col * (w + gapX);
    int y = startY + row * (h + gapY);
    uint16_t color = (i == 9) ? TFT_MAROON : (i == 11 ? TFT_DARKGREEN : TFT_NAVY);
    tft.fillRoundRect(x, y, w, h, 6, color);
    tft.setTextColor(TFT_WHITE, color);
    tft.drawString(keys[i], x + w / 2, y + h / 2, 2);
  }
}

void drawCategoriesScreen() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  tft.drawString("AIRKEY", 160, 24, 4);

  for (int i = 0; i < TOTAL_CATS; i++) {
    int y = 55 + i * 50;
    tft.fillRoundRect(30, y, 260, 40, 8, TFT_NAVY);
    tft.setTextColor(TFT_WHITE, TFT_NAVY);
    tft.drawString(categories[i], 160, y + 20, 4);
  }

  tft.fillRoundRect(220, 202, 80, 28, 6, TFT_MAROON);
  tft.setTextColor(TFT_WHITE, TFT_MAROON);
  tft.drawString("LOCK", 260, 216, 2);
}

void drawAccountsScreen(int catIdx) {
  tft.fillScreen(TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  tft.drawString(categories[catIdx], 160, 22, 4);

  int row = 0;
  for (int i = 0; i < TOTAL_ACCOUNTS; i++) {
    if (String(vault[i].category) == categories[catIdx]) {
      int y = 50 + row * 48;
      tft.fillRoundRect(25, y, 270, 38, 8, TFT_DARKGREEN);
      tft.setTextColor(TFT_WHITE, TFT_DARKGREEN);
      tft.drawString(vault[i].site, 160, y + 19, 2);
      row++;
    }
  }

  tft.fillRoundRect(20, 202, 80, 28, 6, TFT_DARKGREY);
  tft.setTextColor(TFT_WHITE, TFT_DARKGREY);
  tft.drawString("BACK", 60, 216, 2);
}

void drawRevealScreen(int accIdx) {
  tft.fillScreen(TFT_BLACK);
  tft.setTextDatum(MC_DATUM);

  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  tft.drawString(vault[accIdx].site, 160, 28, 4);

  tft.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
  tft.drawString("USER / EMAIL:", 160, 72, 2);
  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  tft.drawString(vault[accIdx].username, 160, 96, 2);

  tft.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
  tft.drawString("PASSWORD:", 160, 130, 2);
  tft.fillRoundRect(20, 144, 280, 36, 6, TFT_DARKGREY);
  tft.setTextColor(TFT_WHITE, TFT_DARKGREY);
  tft.drawString(vault[accIdx].password, 160, 162, 2);

  tft.fillRoundRect(100, 198, 120, 30, 6, TFT_MAROON);
  tft.setTextColor(TFT_WHITE, TFT_MAROON);
  tft.drawString("HIDE NOW", 160, 213, 2);
}

void handleTouch(int tx, int ty) {
  if (currentState == SCREEN_PIN) {
    int startX = 40, startY = 92, w = 74, h = 32, gapX = 9, gapY = 6;
    const char* keys[12] = {"1","2","3","4","5","6","7","8","9","CLR","0","OK"};
    for (int i = 0; i < 12; i++) {
      int col = i % 3;
      int row = i / 3;
      int x = startX + col * (w + gapX);
      int y = startY + row * (h + gapY);
      if (tx >= x && tx <= x + w && ty >= y && ty <= y + h) {
        if (i == 9) {
          enteredPin = "";
          drawPinScreen(false);
        } else if (i == 11) {
          if (enteredPin == MASTER_PIN) {
            enteredPin = "";
            currentState = SCREEN_CATEGORIES;
            drawCategoriesScreen();
          } else {
            enteredPin = "";
            drawPinScreen(true);
          }
        } else {
          if (enteredPin.length() < 8) {
            enteredPin += keys[i];
            drawPinScreen(false);
          }
        }
        return;
      }
    }
  } else if (currentState == SCREEN_CATEGORIES) {
    for (int i = 0; i < TOTAL_CATS; i++) {
      int y = 55 + i * 50;
      if (tx >= 30 && tx <= 290 && ty >= y && ty <= y + 40) {
        selectedCatIndex = i;
        currentState = SCREEN_ACCOUNTS;
        drawAccountsScreen(i);
        return;
      }
    }
    if (tx >= 220 && tx <= 300 && ty >= 202 && ty <= 230) {
      currentState = SCREEN_PIN;
      drawPinScreen(false);
    }
  } else if (currentState == SCREEN_ACCOUNTS) {
    int row = 0;
    for (int i = 0; i < TOTAL_ACCOUNTS; i++) {
      if (String(vault[i].category) == categories[selectedCatIndex]) {
        int y = 50 + row * 48;
        if (tx >= 25 && tx <= 295 && ty >= y && ty <= y + 38) {
          selectedAccountIndex = i;
          revealStartTime = millis();
          currentState = SCREEN_REVEAL;
          drawRevealScreen(i);
          return;
        }
        row++;
      }
    }
    if (tx >= 20 && tx <= 100 && ty >= 202 && ty <= 230) {
      currentState = SCREEN_CATEGORIES;
      drawCategoriesScreen();
    }
  } else if (currentState == SCREEN_REVEAL) {
    if (tx >= 100 && tx <= 220 && ty >= 198 && ty <= 228) {
      selectedAccountIndex = -1;
      currentState = SCREEN_ACCOUNTS;
      drawAccountsScreen(selectedCatIndex);
    }
  }
}

void setup() {
  disableRadios();

  tft.init();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);

  touchscreenSPI.begin(XPT2046_CLK, XPT2046_MISO, XPT2046_MOSI, XPT2046_CS);
  ts.begin(touchscreenSPI);
  ts.setRotation(1);

  drawPinScreen(false);
}

void loop() {
  if (currentState == SCREEN_REVEAL) {
    if (millis() - revealStartTime >= REVEAL_DURATION_MS) {
      selectedAccountIndex = -1;
      currentState = SCREEN_ACCOUNTS;
      drawAccountsScreen(selectedCatIndex);
    }
  }

  if (ts.tirqTouched() && ts.touched()) {
    if (millis() - lastTouchTime > 250) {
      TS_Point p = ts.getPoint();
      int tx = map(p.x, 200, 3800, 0, 320);
      int ty = map(p.y, 240, 3800, 0, 240);
      lastTouchTime = millis();
      handleTouch(tx, ty);
    }
  }
}