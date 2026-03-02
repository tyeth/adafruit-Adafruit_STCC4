/*!
 * @file STCC4_TFT_demo.ino
 *
 * TFT demo for STCC4 CO2 Sensor on Feather ESP32-S2 TFT
 * Displays CO2, temperature, and humidity as large text readouts
 *
 * Hardware:
 *  - Adafruit Feather ESP32-S2 TFT
 *  - STCC4 CO2 Sensor breakout (I2C)
 *
 * Written by Limor Fried/Ladyada for Adafruit Industries.
 * BSD license, all text above must be included in any redistribution
 */

#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <Adafruit_STCC4.h>
#include <Fonts/FreeSans12pt7b.h>
#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Wire.h>

Adafruit_ST7789 tft = Adafruit_ST7789(TFT_CS, TFT_DC, TFT_RST);
Adafruit_STCC4 stcc4;

#define SCREEN_WIDTH 240
#define SCREEN_HEIGHT 135

#define COLOR_CO2_GOOD 0x07E0
#define COLOR_CO2_MED 0xFFE0
#define COLOR_CO2_BAD 0xF800
#define COLOR_TITLE 0xFFFF
#define COLOR_TEMP 0xFD20
#define COLOR_HUMID 0x07FF
#define COLOR_LABEL 0xAD55

int16_t prevCO2 = -1;
float prevTemp = -999;
float prevHumid = -999;

uint16_t getCO2Color(uint16_t co2) {
  if (co2 < 800)
    return COLOR_CO2_GOOD;
  else if (co2 < 1200)
    return COLOR_CO2_MED;
  else
    return COLOR_CO2_BAD;
}

void setup() {
  Serial.begin(115200);
  unsigned long start = millis();
  while (!Serial && (millis() - start < 3000))
    delay(10);

  Serial.println(F("STCC4 CO2 Sensor TFT Demo"));

  pinMode(TFT_BACKLITE, OUTPUT);
  digitalWrite(TFT_BACKLITE, HIGH);
  pinMode(TFT_I2C_POWER, OUTPUT);
  digitalWrite(TFT_I2C_POWER, HIGH);
  delay(10);

  tft.init(135, 240);
  tft.setRotation(3);
  tft.fillScreen(ST77XX_BLACK);

  tft.setFont(&FreeSansBold9pt7b);
  tft.setTextColor(COLOR_TITLE);
  tft.setCursor(2, 16);
  tft.print(F("Adafruit STCC4 CO2 Demo"));

  Wire.begin();

  if (!stcc4.begin()) {
    Serial.println(F("Failed to find STCC4 sensor!"));
    tft.setFont(&FreeSansBold18pt7b);
    tft.setTextColor(ST77XX_RED);
    tft.setCursor(20, 75);
    tft.print(F("No Sensor!"));
    while (1)
      delay(100);
  }

  Serial.println(F("STCC4 found!"));

  tft.setFont(&FreeSans12pt7b);
  tft.setTextColor(ST77XX_YELLOW);
  tft.setCursor(30, 75);
  tft.print(F("Conditioning..."));

  Serial.println(F("Performing conditioning..."));
  stcc4.performConditioning();
  Serial.println(F("Conditioning complete!"));

  stcc4.enableContinuousMeasurement(true);
  Serial.println(F("Continuous measurement enabled"));

  tft.fillScreen(ST77XX_BLACK);

  // Title
  tft.setFont(&FreeSansBold9pt7b);
  tft.setTextColor(COLOR_TITLE);
  tft.setCursor(2, 16);
  tft.print(F("Adafruit STCC4 CO2 Demo"));

  // Static labels
  tft.setFont(&FreeSans9pt7b);
  tft.setTextColor(COLOR_LABEL);
  tft.setCursor(10, 100);
  tft.print(F("Temp"));
  tft.setCursor(130, 100);
  tft.print(F("RH"));
}

void loop() {
  uint16_t co2, status;
  float temperature, humidity;

  if (stcc4.readMeasurement(&co2, &temperature, &humidity, &status)) {
    Serial.print(F("CO2: "));
    Serial.print(co2);
    Serial.print(F(" ppm | Temp: "));
    Serial.print(temperature, 1);
    Serial.print(F(" C | Humidity: "));
    Serial.print(humidity, 1);
    Serial.print(F(" % | Status: 0x"));
    Serial.println(status, HEX);

    // CO2 - label on left, big number to its right
    if (co2 != prevCO2) {
      uint16_t color = getCO2Color(co2);
      tft.fillRect(0, 22, SCREEN_WIDTH, 55, ST77XX_BLACK);
      // "CO2" label
      tft.setFont(&FreeSansBold9pt7b);
      tft.setTextColor(COLOR_LABEL);
      tft.setCursor(10, 55);
      tft.print(F("CO2"));
      // Big ppm value
      tft.setFont(&FreeSansBold18pt7b);
      tft.setTextColor(color);
      tft.setCursor(55, 65);
      tft.print(co2);
      // Units
      tft.setFont(&FreeSans9pt7b);
      tft.print(F(" ppm"));
      prevCO2 = co2;
    }

    // Temperature
    if (abs(temperature - prevTemp) > 0.1) {
      tft.fillRect(0, 105, 125, 30, ST77XX_BLACK);
      tft.setFont(&FreeSans12pt7b);
      tft.setTextColor(COLOR_TEMP);
      tft.setCursor(10, 128);
      tft.print(temperature, 1);
      tft.print(F(" C"));
      prevTemp = temperature;
    }

    // Humidity
    if (abs(humidity - prevHumid) > 0.1) {
      tft.fillRect(125, 105, 115, 30, ST77XX_BLACK);
      tft.setFont(&FreeSans12pt7b);
      tft.setTextColor(COLOR_HUMID);
      tft.setCursor(130, 128);
      tft.print(humidity, 1);
      tft.print(F(" %"));
      prevHumid = humidity;
    }
  } else {
    Serial.println(F("Failed to read STCC4 sensor!"));
  }

  delay(1000);
}
