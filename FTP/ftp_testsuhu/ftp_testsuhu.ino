#include <OneWire.h>
#include <DallasTemperature.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Pin setup
#define ONE_WIRE_BUS 2     // Data pin DS18B20
#define RELAY_PIN 7        // Relay untuk water pump

// Setup objek
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);
LiquidCrystal_I2C lcd(0x27, 16, 2); // Alamat LCD I2C biasanya 0x27 atau 0x3F

void setup() {
  Serial.begin(9600);
  sensors.begin();
  lcd.begin(0x27, 16, 2);
  lcd.backlight();
  
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW); // Matikan relay saat awal

  lcd.setCursor(0, 0);
  lcd.print("Suhu: ");
}

void loop() {
  sensors.requestTemperatures(); // Minta data suhu
  float tempC = sensors.getTempCByIndex(0);

  Serial.print("Suhu: ");
  Serial.println(tempC);

  // Tampilkan di LCD
  lcd.setCursor(6, 0);
  lcd.print("      "); // Bersihkan area sebelumnya
  lcd.setCursor(6, 0);
  lcd.print(tempC);
  lcd.print((char)223); // simbol derajat
  lcd.print("C");

  // Cek suhu
  if (tempC > 28.0) {
    digitalWrite(RELAY_PIN, LOW); // Aktifkan pompa
    lcd.setCursor(0, 1);
    lcd.print("Pompa: Aktif    ");
  } else {
    digitalWrite(RELAY_PIN, HIGH); // Matikan pompa
    lcd.setCursor(0, 1);
    lcd.print("Pompa: Mati     ");
  }

  delay(1000); // Delay 1 detik
}
