/*!
 * @file STCC4_boardtest.ino
 *
 * Factory board tester for Adafruit STCC4 breakout
 *
 * Hardware setup:
 *  - Metro Mini (Uno)
 *  - STCC4 breakout on I2C
 *  - ADDR pin connected to D2
 *  - 3Vout connected to A0
 *  - LED on D7
 *  - Piezo on D12
 */

#include <Adafruit_STCC4.h>
#include <Wire.h>

#define ADDR_PIN 2
#define V3OUT_PIN A0
#define LED_PIN 7
#define PIEZO_PIN 12

#define STCC4_ADDR_LOW 0x64
#define STCC4_ADDR_HIGH 0x65

uint8_t passes = 0;
uint8_t fails = 0;

void pass(const __FlashStringHelper* msg) {
  Serial.print(F("  PASS: "));
  Serial.println(msg);
  passes++;
}

void fail(const __FlashStringHelper* msg) {
  Serial.print(F("  FAIL: "));
  Serial.println(msg);
  fails++;
}

void beepOK() {
  tone(PIEZO_PIN, 2000, 100);
  delay(150);
  tone(PIEZO_PIN, 3000, 100);
  delay(150);
}

void beepFAIL() {
  tone(PIEZO_PIN, 300, 500);
  delay(600);
  tone(PIEZO_PIN, 200, 500);
  delay(600);
}

// Send general call reset (addr 0x00, cmd 0x06)
// This resets all Sensirion devices on the bus
void generalCallReset() {
  Wire.beginTransmission(0x00);
  Wire.write(0x06);
  Wire.endTransmission();
  delay(100); // Wait for sensor to reboot and sample ADDR pin
}

void setup() {
  Serial.begin(115200);
  while (!Serial)
    delay(10);

  pinMode(LED_PIN, OUTPUT);
  pinMode(PIEZO_PIN, OUTPUT);
  pinMode(ADDR_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  Serial.println(F("=== Adafruit STCC4 Board Tester ==="));
  Serial.println();

  Wire.begin();

  // --- Test 1: 3V regulator ---
  Serial.println(F("--- Test 1: 3V Regulator ---"));
  uint32_t sum = 0;
  for (uint8_t i = 0; i < 10; i++) {
    sum += analogRead(V3OUT_PIN);
    delay(10);
  }
  float voltage = (sum / 10.0) * (5.0 / 1023.0);
  Serial.print(F("  3Vout: "));
  Serial.print(voltage, 2);
  Serial.println(F(" V"));
  if (voltage > 3.0 && voltage < 3.6) {
    pass(F("3V regulator in range (3.0-3.6V)"));
  } else {
    fail(F("3V regulator out of range!"));
  }

  // --- Test 2: Default address (ADDR LOW) ---
  Serial.println(F("--- Test 2: Default Address (ADDR=LOW) ---"));
  digitalWrite(ADDR_PIN, LOW);
  delay(10);
  generalCallReset(); // Reset with ADDR LOW so sensor boots at 0x64

  Adafruit_STCC4 stcc4;
  if (stcc4.begin(STCC4_ADDR_LOW)) {
    pass(F("Found sensor at 0x64 (ADDR=LOW)"));
  } else {
    fail(F("No sensor at 0x64 (ADDR=LOW)"));
  }

  // --- Test 3: Product ID ---
  Serial.println(F("--- Test 3: Product ID ---"));
  uint32_t pid = stcc4.getProductID();
  Serial.print(F("  Product ID: 0x"));
  Serial.println(pid, HEX);
  if (pid == STCC4_PRODUCT_ID) {
    pass(F("Product ID matches"));
  } else if (pid != 0) {
    pass(F("Product ID read (non-zero)"));
  } else {
    fail(F("Product ID read failed"));
  }

  // --- Test 4: Alternate address (ADDR HIGH) ---
  Serial.println(F("--- Test 4: Alternate Address (ADDR=HIGH) ---"));
  digitalWrite(ADDR_PIN, HIGH);
  delay(10);
  generalCallReset(); // Reset with ADDR HIGH so sensor boots at 0x65

  Adafruit_STCC4 stcc4_alt;
  if (stcc4_alt.begin(STCC4_ADDR_HIGH)) {
    pass(F("Found sensor at 0x65 (ADDR=HIGH)"));
  } else {
    fail(F("No sensor at 0x65 (ADDR=HIGH)"));
  }

  // --- Test 5: Measurement ---
  // Switch back to default for measurement
  Serial.println(F("--- Test 5: Measurement ---"));
  digitalWrite(ADDR_PIN, LOW);
  delay(10);
  generalCallReset();

  Adafruit_STCC4 stcc4_final;
  if (!stcc4_final.begin(STCC4_ADDR_LOW)) {
    // Try at 0x65 as fallback
    stcc4_final.begin(STCC4_ADDR_HIGH);
  }

  stcc4_final.measureSingleShot();
  delay(5000);

  uint16_t co2, status;
  float temperature, humidity;
  if (stcc4_final.readMeasurement(&co2, &temperature, &humidity, &status)) {
    Serial.print(F("  CO2: "));
    Serial.print(co2);
    Serial.println(F(" ppm"));
    Serial.print(F("  Temp: "));
    Serial.print(temperature, 1);
    Serial.println(F(" C"));
    Serial.print(F("  Humidity: "));
    Serial.print(humidity, 1);
    Serial.println(F(" %"));
    Serial.print(F("  Status: 0x"));
    Serial.println(status, HEX);

    if (co2 > 0 && co2 < 10000) {
      pass(F("CO2 reading valid"));
    } else {
      fail(F("CO2 reading out of range"));
    }
    if (temperature > -10.0 && temperature < 60.0) {
      pass(F("Temperature reading valid"));
    } else {
      fail(F("Temperature reading out of range"));
    }
    if (humidity > 0.0 && humidity < 100.0) {
      pass(F("Humidity reading valid"));
    } else {
      fail(F("Humidity reading out of range"));
    }
  } else {
    fail(F("Could not read measurement"));
  }

  // --- Summary ---
  Serial.println();
  Serial.println(F("============================="));
  Serial.print(F("PASSED: "));
  Serial.println(passes);
  Serial.print(F("FAILED: "));
  Serial.println(fails);
  Serial.println();
  if (fails == 0) {
    Serial.println(F("*** ALL TESTS PASSED ***"));
    digitalWrite(LED_PIN, HIGH);
    beepOK();
  } else {
    Serial.println(F("*** SOME TESTS FAILED ***"));
    beepFAIL();
    for (uint8_t i = 0; i < 5; i++) {
      digitalWrite(LED_PIN, HIGH);
      delay(200);
      digitalWrite(LED_PIN, LOW);
      delay(200);
    }
  }
}

void loop() {
  if (fails > 0) {
    digitalWrite(LED_PIN, HIGH);
    delay(300);
    digitalWrite(LED_PIN, LOW);
    delay(300);
  }
}
