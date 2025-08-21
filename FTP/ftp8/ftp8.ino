#define BLYNK_TEMPLATE_ID "TMPL6m4cvd0nz"
#define BLYNK_TEMPLATE_NAME "KELEMBABAN DAN TEMPERATURE"
#define BLYNK_AUTH_TOKEN "ZHY9bDCXo754OH5uGCkq7Zv1KXSkAyE1"

#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>

#include <LiquidCrystal_I2C.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// ==== PIN DEFINISI ====
#define SOIL_PIN 34         // Analog soil sensor
#define DIR_PIN 26          // L298N IN1 (arah motor stepper)
#define STEP_PIN 27         // L298N IN2 (pulsa step)
#define ENABLE_PIN 25       // L298N ENA (aktifkan motor)
#define RELAY_PIN 4         // Relay untuk water pump
#define ONE_WIRE_BUS 5      // Pin data DS18B20

// ==== OBJEK ====
LiquidCrystal_I2C lcd(0x27, 16, 2);    // Cek alamat I2C jika tidak tampil
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

// Flag agar water pump hanya menyala sekali
bool pumpOn = false;

char ssid[] = "LOGIN WIR";       // Ganti dengan SSID WiFi kamu
char pass[] = "123456788";   // Ganti dengan password WiFi kamu

void setup() {
  Serial.begin(115200);

  // Inisialisasi LCD
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0,0);
  lcd.print("Monitoring Start");

  // Inisialisasi pin
  pinMode(SOIL_PIN, INPUT);
  pinMode(DIR_PIN, OUTPUT);
  pinMode(STEP_PIN, OUTPUT);
  pinMode(ENABLE_PIN, OUTPUT);
  pinMode(RELAY_PIN, OUTPUT);

  // Set awal pompa mati
  digitalWrite(RELAY_PIN, HIGH);      // Relay aktif LOW
  digitalWrite(ENABLE_PIN, LOW);      // Motor disable

  sensors.begin();
  delay(1000);

  // Koneksi Blynk
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
}

void moveStepper(bool direction, int duration_ms) {
  digitalWrite(DIR_PIN, direction);
  digitalWrite(ENABLE_PIN, HIGH);
  unsigned long startTime = millis();

  while (millis() - startTime < duration_ms) {
    digitalWrite(STEP_PIN, HIGH);
    delayMicroseconds(800);
    digitalWrite(STEP_PIN, LOW);
    delayMicroseconds(800);

    Blynk.run();  // Pastikan Blynk tetap jalan selama delay
  }

  digitalWrite(ENABLE_PIN, LOW);  // Matikan motor
}

void loop() {
  Blynk.run();

  // ==== BACA SOIL ====
  int soilRaw = analogRead(SOIL_PIN);
  float soilPercent = map(soilRaw, 4095, 0, 0, 100);  // mapping ADC ke %
  soilPercent = constrain(soilPercent, 0, 100);       // Batasi nilai 0–100

  // ==== BACA SUHU ====
  sensors.requestTemperatures();
  float tempC = sensors.getTempCByIndex(0);

  // ==== TAMPILKAN DI LCD ====
  lcd.setCursor(0, 0);
  lcd.print("Soil:");
  lcd.print(soilPercent);
  lcd.print("%     ");

  lcd.setCursor(0, 1);
  lcd.print("Temp:");
  lcd.print(tempC);
  lcd.print("C      ");

  // ==== KIRIM DATA KE BLYNK ====
  Blynk.virtualWrite(V0, tempC);  // Soil moisture ke Virtual Pin V0
  Blynk.virtualWrite(V1, soilPercent);        // Temperature ke Virtual Pin V1

  // ==== LOGIKA SOIL MOISTURE ====
  if (soilPercent < 30.0) {
    Serial.println("Soil kering, gerakkan motor");
    moveStepper(true, 10000);   // kanan 10s
    delay(500);
    moveStepper(false, 10000);  // kiri 10s
  }

  // ==== LOGIKA SUHU ====
  if (tempC > 30.0 && !pumpOn) {
    Serial.println("Suhu panas, pompa aktif");
    digitalWrite(RELAY_PIN, LOW);   // ON (relay aktif LOW)
    delay(15000);
    digitalWrite(RELAY_PIN, HIGH);  // OFF
    pumpOn = true;
  }

  // Reset flag jika suhu sudah turun
  if (tempC <= 30.0) {
    pumpOn = false;
  }

  delay(1000);
}
