#include <Ticker.h>
#include <RTClib.h>
#include <PxMatrix.h>
#include <WiFiManager.h>
#include <ESP8266WiFi.h>
#include <time.h>
#include <ArduinoOTA.h>  // ✅ Add OTA library

Ticker display_ticker;
RTC_DS3231 rtc;

// HUB75 pin mapping for NodeMCU
#define P_LAT 16  // D0
#define P_A   1   // D1
#define P_B   0   // D2
#define P_C   15  // D8
#define P_OE  2   // D4
#define P_D   12  // D6

PxMATRIX display(64, 32, P_LAT, P_OE, P_A, P_B, P_C, P_D);

// Colors
uint16_t myWHITE = display.color565(255, 255, 255);
uint16_t myRED   = display.color565(17, 3, 3);
uint16_t myBLUE  = display.color565(0, 0, 255);

// Display refresh ISR
void display_updater() {
  display.display(60);
}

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

void clock1() {
static int lastMinute = -1;
  static bool colonRed = true;
  static unsigned long lastBlink = 0;

  DateTime now = rtc.now();
  int currentMinute = now.minute();
  int currentHour = now.hour();
  bool isPM = currentHour >= 12;

  if (currentHour == 0) currentHour = 12;
  else if (currentHour > 12) currentHour -= 12;

  if (millis() - lastBlink >= 1000) {
    colonRed = !colonRed;
    lastBlink = millis();
  }

  if (currentMinute != lastMinute) {
    display.fillScreen(myRED);
    lastMinute = currentMinute;
  }

  char hourStr[3];
  char minuteStr[3];
  sprintf(hourStr, "%02d", currentHour);
  sprintf(minuteStr, "%02d", currentMinute);

  display.setTextColor(myWHITE);
  display.setTextSize(2);
  display.setCursor(3, 8);
  display.print(hourStr);

  display.setTextColor(colonRed ? myWHITE : myRED);
  display.setCursor(27, 8);
  display.print(":");

  display.setTextColor(myWHITE);
  display.setCursor(36, 8);
  display.print(minuteStr);

  display.showBuffer();

}


// ===== Setup OTA ====
void setupOTA() {
  ArduinoOTA.onStart([]() {
    Serial.println("🔄 OTA Start");
  });
  ArduinoOTA.onEnd([]() {
    Serial.println("\n✅ OTA End");
  });
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    Serial.printf("OTA Progress: %u%%\r", (progress * 100) / total);
  });
  ArduinoOTA.onError([](ota_error_t error) {
    Serial.printf("❌ OTA Error [%u]: ", error);
    if (error == OTA_AUTH_ERROR) Serial.println("Auth Failed");
    else if (error == OTA_BEGIN_ERROR) Serial.println("Begin Failed");
    else if (error == OTA_CONNECT_ERROR) Serial.println("Connect Failed");
    else if (error == OTA_RECEIVE_ERROR) Serial.println("Receive Failed");
    else if (error == OTA_END_ERROR) Serial.println("End Failed");
  });

  ArduinoOTA.begin();
  Serial.println("✅ OTA Ready");
}

void setup() {
  Serial.begin(115200);
  
  // Display init
  display.begin(16);
  display.fillScreen(myRED);
  display.setTextColor(myWHITE);
  display.setCursor(2, 5);
  display.setTextSize(1);
  display.print("SONVISAGE");
  display.setCursor(1, 17);
  display.print("MEDIBOARDS");
  display.showBuffer();
  delay(4000);
  display_ticker.attach(0.002, display_updater);
  
  // WiFiManager Setup
  WiFiManager wifiManager;
  wifiManager.setTimeout(180);
  if (!wifiManager.autoConnect("NOH_Clock")) {
    Serial.println("❌ WiFi failed, restarting...");
    ESP.restart();
    delay(1000);
  }
  Serial.println("✅ Connected to WiFi!");

  // Setup OTA
  setupOTA();  // ✅ Call OTA setup

  // Init RTC
  if (!rtc.begin()) {
    Serial.println("❌ Couldn't find RTC!");
    while (1);
  }

  if (rtc.lostPower()) {
    Serial.println("⚠️ RTC lost power, syncing time...");
    syncRTCFromNTP();
  }

  display.fillScreen(myRED);
}

void loop() {
ArduinoOTA.handle();  // ✅ Handle OTA requests
clock1();
  
}
