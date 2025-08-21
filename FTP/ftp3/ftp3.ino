#include <OneWire.h>
#include <DallasTemperature.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Konstanta & Pin
#define ONE_WIRE_BUS 2
#define RELAY_PIN 7
#define SOIL_PIN A0
#define TEMP_LIMIT 30.0

#define RELAY_ON LOW
#define RELAY_OFF HIGH

OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);
LiquidCrystal_I2C lcd(0x27, 16, 2);

bool pumpActive = false;
unsigned long pumpStartTime = 0;

void setup() {
  Serial.begin(9600);
  sensors.begin();
  lcd.begin(16, 2);
  lcd.backlight();

  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, RELAY_OFF);

  pinMode(SOIL_PIN, INPUT);

  Serial.println("Program dimulai...");
}

void loop() {
  sensors.requestTemperatures();
  float tempC = sensors.getTempCByIndex(0);
  int soilRaw = analogRead(SOIL_PIN);
  int soilPercent = map(soilRaw, 1023, 0, 0, 100); // 100% = basah

  // --- Tampilkan ke Serial ---
  Serial.print("Temp: ");
  Serial.print(tempC);
  Serial.print(" SM: ");
  Serial.print(soilPercent);
  Serial.println(" %");

  // --- Logika Pompa ---
  if (tempC > TEMP_LIMIT) {
    if (!pumpActive) {
      pumpActive = true;
      pumpStartTime = millis();
      digitalWrite(RELAY_PIN, RELAY_ON);
      Serial.println("Pompa DINYALAKAN karena suhu > 26°C");
    } else if (millis() - pumpStartTime >= 15000) {
      // Sudah lebih dari 15 detik, matikan pompa
      pumpActive = false;
      digitalWrite(RELAY_PIN, RELAY_OFF);
      Serial.println("Pompa DIMATIKAN setelah 15 detik");
    }
  } else {
    // Jika suhu turun, matikan pompa segera
    if (pumpActive) {
      pumpActive = false;
      digitalWrite(RELAY_PIN, RELAY_OFF);
      Serial.println("Pompa DIMATIKAN karena suhu turun < 26°C");
    }
  }

  // --- Tampilkan ke LCD ---
  lcd.setCursor(0, 0);
  lcd.print("S:");
  lcd.print(tempC);
  lcd.print((char)223);
  lcd.print("");

  lcd.setCursor(9, 0);
  lcd.print("SM:");
  lcd.print(soilPercent);
  lcd.print("% ");

  lcd.setCursor(0, 1);
  if (pumpActive)
    lcd.print("Pompa: ON    ");
  else
    lcd.print("Pompa: OFF     ");

  delay(500);
}
