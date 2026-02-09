#include <Wire.h>
#include "RTClib.h"
#include <ESP32-VirtualMatrixPanel-I2S-DMA.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <time.h>

// Matrix configuration
#define PANEL_RES_X 64
#define PANEL_RES_Y 32
#define PANEL_CHAIN 1

MatrixPanel_I2S_DMA *display = nullptr;
RTC_DS3231 rtc;  // Create RTC object

// Colors
uint16_t myWHITE;
uint16_t myRED;
uint16_t myBLUE;
uint16_t myBLACK;
void syncRTCFromNTP() {
  configTime(3600, 0, "pool.ntp.org", "time.nist.gov");  // GMT+1 for Nigeria
  Serial.print("⌛ Waiting for NTP time");

  while (time(nullptr) < 100000) {
    delay(500);
    Serial.print(".");
  }

  time_t now = time(nullptr);
  struct tm* timeinfo = localtime(&now);
  rtc.adjust(DateTime(
    timeinfo->tm_year + 1900,
    timeinfo->tm_mon + 1,
    timeinfo->tm_mday,
    timeinfo->tm_hour,
    timeinfo->tm_min,
    timeinfo->tm_sec
  ));
  Serial.println("\n✅ RTC synced from NTP");
}

void setup() {
  Serial.begin(115200);

  // ===== WiFi Connection via WiFiManager =====
  WiFiManager wm;
  wm.setTimeout(180);  // 3 minutes
  if (!wm.autoConnect("MediBoard_Clock")) {
    Serial.println("❌ Failed to connect, restarting...");
    ESP.restart();
  }
  Serial.println("✅ Connected to WiFi!");

  // ===== Initialize I2C and RTC =====
  Wire.begin(21, 22);  // I2C pins for ESP32
  if (!rtc.begin()) {
    Serial.println("❌ Couldn't find RTC");
    while (1);
  }

  if (rtc.lostPower()) {
    Serial.println("⚠️ RTC lost power, syncing from NTP...");
    syncRTCFromNTP();
  }

  // ===== Initialize LED Matrix =====
  HUB75_I2S_CFG mxconfig(PANEL_RES_X, PANEL_RES_Y, PANEL_CHAIN);
  mxconfig.gpio.r1 = 32;
  mxconfig.gpio.g1 = 33;
  mxconfig.gpio.b1 = 23;
  mxconfig.gpio.r2 = 19;
  mxconfig.gpio.g2 = 25;
  mxconfig.gpio.b2 = 18;
  mxconfig.gpio.a  = 5;
  mxconfig.gpio.b  = 27;
  mxconfig.gpio.c  = 17;
  mxconfig.gpio.d  = 14;
  mxconfig.gpio.e  = 26;
  mxconfig.gpio.lat= 12;
  mxconfig.gpio.oe = 4;
  mxconfig.gpio.clk= 16;
  mxconfig.driver = HUB75_I2S_CFG::FM6124;

  display = new MatrixPanel_I2S_DMA(mxconfig);
  if (!display->begin()) {
    Serial.println("❌ Matrix initialization failed!");
    while (1);
  }

  display->setBrightness8(255);
  display->clearScreen();
myBLACK = display->color565(0, 0, 0);

  myWHITE = display->color565(255, 255, 255);
  myRED   = display->color565(255, 0, 0);
  myBLUE  = display->color565(0, 0, 255);

 
  display->setTextColor(myRED);
  display->fillScreen(myBLACK);
}

void loop() {
  static bool colonBlink = true;
  static unsigned long lastBlink = 0;

  DateTime now = rtc.now();

  if (millis() - lastBlink >= 1000) {
    colonBlink = !colonBlink;
    lastBlink = millis();
  }

  int displayHour = now.hour();
  if (displayHour == 0) displayHour = 12;
  else if (displayHour > 12) displayHour -= 12;

  char hourStr[3];
  char minuteStr[3];
  sprintf(hourStr, "%02d", displayHour);
  sprintf(minuteStr, "%02d", now.minute());

  display->fillScreen(myBLACK);

  display->setTextColor(myRED);
  display->setTextSize(2);
  display->setCursor(3, 8);
  display->print(hourStr);

  display->setTextColor(colonBlink ? myRED : myBLACK);
  display->setCursor(27, 8);
  display->print(":");

  display->setTextColor(myRED);
  display->setCursor(36, 8);
  display->print(minuteStr);

  delay(100);
}
