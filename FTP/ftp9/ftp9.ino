#define BLYNK_TEMPLATE_ID "TMPL6Aml6ycdp"
#define BLYNK_TEMPLATE_NAME "Kompos"
#define BLYNK_AUTH_TOKEN "qdcY4AK8Lpp3f29995PVhHjPj9LWycHb"

#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <LiquidCrystal_I2C.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// ======== PIN DEFINISI ========
#define SOIL_PIN 34          // Sensor kelembaban tanah (analog)
#define RELAY_PIN 4          // Relay untuk pompa air
#define ONE_WIRE_BUS 5       // DS18B20

// Motor Stepper + L298N
#define IN1 25
#define IN2 26
#define IN3 27
#define IN4 14

// ======== OBJEK ========
LiquidCrystal_I2C lcd(0x27, 16, 2);
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

// Stepper sequence (full step)
int stepperSteps[4][4] = {
  {1, 0, 1, 0},
  {0, 1, 1, 0},
  {0, 1, 0, 1},
  {1, 0, 0, 1}
};

bool pumpOn = false;
char ssid[] = "cipu";
char pass[] = "cipacipwu";

// ======== SETUP ========
void setup() {
  Serial.begin(115200);

  // LCD
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Monitoring Start");

  // Pin mode
  pinMode(SOIL_PIN, INPUT);
  pinMode(RELAY_PIN, OUTPUT);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  digitalWrite(RELAY_PIN, HIGH); // Pompa mati

  sensors.begin();
  delay(1000);

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
}

// ======== STEP MOTOR ========
void stepMotor(int step) {
  digitalWrite(IN1, stepperSteps[step][0]);
  digitalWrite(IN2, stepperSteps[step][1]);
  digitalWrite(IN3, stepperSteps[step][2]);
  digitalWrite(IN4, stepperSteps[step][3]);
}

void putarStepper(bool clockwise, unsigned long durasi_ms) {
  unsigned long startTime = millis();
  int i = 0;
  while (millis() - startTime < durasi_ms) {
    int stepIndex = clockwise ? (i % 4) : (3 - (i % 4));
    stepMotor(stepIndex);
    delay(5); // Sesuaikan speed
    i++;
    Blynk.run(); // agar tetap terhubung ke server
  }

  // Matikan semua output
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

// ======== LOOP ========
void loop() {
  Blynk.run();

  // Baca kelembaban tanah
  int soilRaw = analogRead(SOIL_PIN);
  float soilPercent = map(soilRaw, 4095, 0, 0, 100);
  soilPercent = constrain(soilPercent, 0, 100);

  // Baca suhu
  sensors.requestTemperatures();
  float tempC = sensors.getTempCByIndex(0);

  // LCD
  lcd.setCursor(0, 0);
  lcd.print("Soil:");
  lcd.print(soilPercent);
  lcd.print("%     ");

  lcd.setCursor(0, 1);
  lcd.print("Temp:");
  lcd.print(tempC);
  lcd.print("C      ");

  // Kirim ke Blynk
  Blynk.virtualWrite(V0, tempC);
  Blynk.virtualWrite(V1, soilPercent);

  // Jika tanah kering, putar stepper kanan dan kiri
  if (soilPercent < 30.0) {
    Serial.println("Soil kering, motor gerak");
    putarStepper(true, 10000);
    delay(500);
    putarStepper(false, 10000);
  }

  // Jika suhu panas, aktifkan pompa
  if (tempC > 30.0 && !pumpOn) {
    Serial.println("Suhu panas, pompa ON");
    digitalWrite(RELAY_PIN, LOW);  // Aktif (relay aktif LOW)
    delay(15000);
    digitalWrite(RELAY_PIN, HIGH); // Mati
    pumpOn = true;
  }

  if (tempC <= 30.0) {
    pumpOn = false;
  }

  delay(1000);
}
