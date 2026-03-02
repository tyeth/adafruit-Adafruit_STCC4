/*!
 * @file STCC4_TFT_demo.ino
 *
 * TFT demo for STCC4 CO2 Sensor on Feather ESP32-S2 TFT
 * Displays CO2 as a color-coded bar graph with temperature and humidity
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
#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Wire.h>

// Feather ESP32-S2 TFT built-in display
Adafruit_ST7789 tft = Adafruit_ST7789(TFT_CS, TFT_DC, TFT_RST);

// STCC4 CO2 sensor
Adafruit_STCC4 stcc4;

// Display layout constants (240x135 landscape)
#define SCREEN_WIDTH 240
#define SCREEN_HEIGHT 135

// CO2 bar graph layout (big prominent bar)
#define BAR_X 10
#define BAR_WIDTH 160
#define BAR_HEIGHT 40
#define BAR_Y 40

// CO2 scale
#define CO2_MIN 0
#define CO2_MAX 5000

// Y positions
#define TITLE_Y 18
#define CO2_LABEL_Y 32
#define TEMP_Y 105
#define HUMID_Y 125

// Colors
#define COLOR_CO2_GOOD 0x07E0 // Green (<800 ppm)
#define COLOR_CO2_MED 0xFFE0  // Yellow (800-1200 ppm)
#define COLOR_CO2_BAD 0xF800  // Red (>1200 ppm)
#define COLOR_BAR_BG 0x2104   // Dark gray
#define COLOR_TITLE 0xFFFF    // White
#define COLOR_TEMP 0xFD20     // Orange
#define COLOR_HUMID 0x07FF    // Cyan

// Previous values for flicker-free updates
int16_t prevCO2 = -1;
float prevTemp = -999;
float prevHumid = -999;

// Get CO2 color based on ppm value
uint16_t getCO2Color(uint16_t co2) {
  if (co2 < 800) {
    return COLOR_CO2_GOOD;
  } else if (co2 < 1200) {
    return COLOR_CO2_MED;
  } else {
    return COLOR_CO2_BAD;
  }
}

void setup() {
  Serial.begin(115200);
  unsigned long start = millis();
  while (!Serial && (millis() - start < 3000)) {
    delay(10);
  }

  Serial.println(F("STCC4 CO2 Sensor TFT Demo"));

  // Enable TFT power
  pinMode(TFT_BACKLITE, OUTPUT);
  digitalWrite(TFT_BACKLITE, HIGH);
  pinMode(TFT_I2C_POWER, OUTPUT);
  digitalWrite(TFT_I2C_POWER, HIGH);
  delay(10);

  // Initialize TFT
  tft.init(135, 240);
  tft.setRotation(3);
  tft.fillScreen(ST77XX_BLACK);

  // Draw title with nice font
  tft.setFont(&FreeSansBold9pt7b);
  tft.setTextColor(COLOR_TITLE);
  tft.setCursor(0, TITLE_Y);
  tft.print(F("Adafruit STCC4 CO2 Sensor"));

  // Initialize I2C and sensor
  Wire.begin();

  if (!stcc4.begin()) {
    Serial.println(F("Failed to find STCC4 sensor!"));
    tft.setFont(&FreeSansBold9pt7b);
    tft.setTextColor(ST77XX_RED);
    tft.setCursor(20, 70);
    tft.print(F("Sensor Error!"));
    tft.setFont(&FreeSans9pt7b);
    tft.setCursor(10, 95);
    tft.print(F("Check wiring"));
    while (1) {
      delay(100);
    }
  }

  Serial.println(F("STCC4 found!"));

  // Show conditioning message
  tft.setFont(&FreeSans9pt7b);
  tft.setTextColor(ST77XX_YELLOW);
  tft.setCursor(50, 75);
  tft.print(F("Conditioning..."));

  // Perform conditioning (takes ~5 seconds)
  Serial.println(F("Performing conditioning..."));
  stcc4.performConditioning();
  Serial.println(F("Conditioning complete!"));

  // Enable continuous measurement mode
  stcc4.enableContinuousMeasurement(true);
  Serial.println(F("Continuous measurement enabled"));

  // Clear conditioning message and draw static UI
  tft.fillScreen(ST77XX_BLACK);

  // Redraw title
  tft.setFont(&FreeSansBold9pt7b);
  tft.setTextColor(COLOR_TITLE);
  tft.setCursor(0, TITLE_Y);
  tft.print(F("Adafruit STCC4 CO2 Sensor"));

  drawStaticUI();
}

void drawStaticUI() {
  // CO2 label
  tft.setFont(&FreeSansBold9pt7b);
  tft.setTextColor(COLOR_TITLE);
  tft.setCursor(BAR_X, CO2_LABEL_Y);
  tft.print(F("CO2"));

  // Bar background and outline
  tft.fillRect(BAR_X, BAR_Y, BAR_WIDTH, BAR_HEIGHT, COLOR_BAR_BG);
  tft.drawRect(BAR_X - 1, BAR_Y - 1, BAR_WIDTH + 2, BAR_HEIGHT + 2,
               COLOR_TITLE);

  // Scale labels
  tft.setFont(NULL); // Small built-in font for scale
  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(BAR_X, BAR_Y + BAR_HEIGHT + 4);
  tft.print(F("0"));
  tft.setCursor(BAR_X + BAR_WIDTH - 24, BAR_Y + BAR_HEIGHT + 4);
  tft.print(F("5000"));
}

void updateCO2Bar(uint16_t co2) {
  uint16_t color = getCO2Color(co2);

  // Calculate bar fill width
  int fillWidth = (int)(((float)co2 / CO2_MAX) * BAR_WIDTH);
  if (fillWidth > BAR_WIDTH) {
    fillWidth = BAR_WIDTH;
  }
  if (fillWidth < 0) {
    fillWidth = 0;
  }

  int prevFillWidth = 0;
  if (prevCO2 >= 0) {
    prevFillWidth = (int)(((float)prevCO2 / CO2_MAX) * BAR_WIDTH);
    if (prevFillWidth > BAR_WIDTH) {
      prevFillWidth = BAR_WIDTH;
    }
    if (prevFillWidth < 0) {
      prevFillWidth = 0;
    }
  }

  // Only redraw if changed
  if (co2 != prevCO2) {
    // Clear and redraw bar
    tft.fillRect(BAR_X, BAR_Y, BAR_WIDTH, BAR_HEIGHT, COLOR_BAR_BG);
    if (fillWidth > 0) {
      tft.fillRect(BAR_X, BAR_Y, fillWidth, BAR_HEIGHT, color);
    }

    // Numeric value to the right of bar
    tft.fillRect(BAR_X + BAR_WIDTH + 8, BAR_Y + 5, 60, 30, ST77XX_BLACK);
    tft.setFont(&FreeSansBold9pt7b);
    tft.setTextColor(color);
    tft.setCursor(BAR_X + BAR_WIDTH + 10, BAR_Y + 25);
    tft.print(co2);
    tft.setFont(&FreeSans9pt7b);
    tft.setCursor(BAR_X + BAR_WIDTH + 10, BAR_Y + 42);
    tft.print(F("ppm"));

    prevCO2 = co2;
  }
}

void updateTemperature(float temp) {
  if (abs(temp - prevTemp) > 0.1) {
    tft.fillRect(0, TEMP_Y - 14, SCREEN_WIDTH, 18, ST77XX_BLACK);
    tft.setFont(&FreeSans9pt7b);
    tft.setTextColor(COLOR_TEMP);
    tft.setCursor(10, TEMP_Y);
    tft.print(F("Temp: "));
    tft.print(temp, 1);
    tft.print(F(" C"));
    prevTemp = temp;
  }
}

void updateHumidity(float humid) {
  if (abs(humid - prevHumid) > 0.1) {
    tft.fillRect(0, HUMID_Y - 14, SCREEN_WIDTH, 18, ST77XX_BLACK);
    tft.setFont(&FreeSans9pt7b);
    tft.setTextColor(COLOR_HUMID);
    tft.setCursor(10, HUMID_Y);
    tft.print(F("Humidity: "));
    tft.print(humid, 1);
    tft.print(F(" %"));
    prevHumid = humid;
  }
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

    updateCO2Bar(co2);
    updateTemperature(temperature);
    updateHumidity(humidity);
  } else {
    Serial.println(F("Failed to read STCC4 sensor!"));
  }

  delay(1000); // Sensor updates at ~1Hz in continuous mode
}
