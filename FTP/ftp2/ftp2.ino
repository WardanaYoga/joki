#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <OneWire.h>
#include <DallasTemperature.h>

#define ONE_WIRE_BUS 2
#define RELAY_PIN 7
#define SOIL_PIN A0

OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);
LiquidCrystal_I2C lcd(0x27, 16, 2);

float soilPercent = 0.0;
int soilValue = 0;
float temperatureC = 0.0;

void setup() {
  Wire.begin();
  Serial.begin(9600);

  sensors.begin();
  lcd.begin(16, 2);
  lcd.backlight();

  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, HIGH); // Pompa mati
}

void loop() {
  // Baca sensor kelembapan
  soilValue = analogRead(SOIL_PIN);
  soilPercent = map(soilValue, 1023, 0, 0, 100);
  soilPercent = constrain(soilPercent, 0, 100);

  // Baca suhu
  sensors.requestTemperatures();
  temperatureC = sensors.getTempCByIndex(0);

  // Serial debug
  Serial.print("Soil Moisture: ");
  Serial.print(soilPercent);
  Serial.print(" %, Temp: ");
  Serial.print(temperatureC);
  Serial.println(" C");

  // Perbarui LCD
  lcd.clear(); // aman digunakan di sini karena update 2 detik sekali
  lcd.setCursor(0, 0);
  lcd.print("Soil:");
  lcd.print((int)soilPercent);
  lcd.print("% Tmp:");
  lcd.print((int)temperatureC);
  lcd.print((char)223);
  lcd.print("C");

  lcd.setCursor(0, 1);
  if (temperatureC > 25) {
    digitalWrite(RELAY_PIN, LOW);  // Pompa ON
    lcd.print ("Status: Pompa ON ");
    delay(15000);
  } else {
    digitalWrite(RELAY_PIN, HIGH); // Pompa OFF
    lcd.print("Status:Pompa OFF");
  }

  delay(10000);
}
