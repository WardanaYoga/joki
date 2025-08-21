#include <OneWire.h>
#include <DallasTemperature.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Konstanta & Pin
#define ONE_WIRE_BUS 2
#define RELAY_PIN 7
#define SOIL_PIN A0
#define TEMP_LIMIT 30.0
#define MOISTURE_LIMIT 40
#define STEPPER_DELAY 5
#define STEPPER_RUNTIME 10000

// Pin stepper (IN1 - IN4)
int IN1 = 8;
int IN2 = 9;
int IN3 = 10;
int IN4 = 11;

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

  // Motor stepper
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  Serial.println("Program dimulai...");
}

void loop() {
  sensors.requestTemperatures();
  float tempC = sensors.getTempCByIndex(0);

  if (tempC == -127.0 || isnan(tempC)) {
    Serial.println("Gagal membaca sensor suhu!");
    lcd.setCursor(0, 0); lcd.print("Suhu: ERROR     ");
    lcd.setCursor(0, 1); lcd.print("Pompa: --       ");
    delay(1000);
    return;
  }

  int soilRaw = analogRead(SOIL_PIN);
  int soilPercent = map(soilRaw, 1023, 0, 0, 100);

  Serial.print("Suhu: "); Serial.print(tempC);
  Serial.print(" °C | SM: "); Serial.print(soilPercent);
  Serial.println(" %");

  // --- Logika Pompa ---
  if (tempC > TEMP_LIMIT) {
    if (!pumpActive) {
      pumpActive = true;
      pumpStartTime = millis();
      digitalWrite(RELAY_PIN, RELAY_ON);
      Serial.println("Pompa DINYALAKAN karena suhu > batas");
    } else if (millis() - pumpStartTime >= 15000) {
      pumpActive = false;
      digitalWrite(RELAY_PIN, RELAY_OFF);
      Serial.println("Pompa DIMATIKAN setelah 15 detik");
    }
  } else {
    if (pumpActive) {
      pumpActive = false;
      digitalWrite(RELAY_PIN, RELAY_OFF);
      Serial.println("Pompa DIMATIKAN karena suhu turun < batas");
    }
  }

  // --- Logika Stepper Motor ---
  if (soilPercent < MOISTURE_LIMIT) {
    Serial.println("Moisture rendah! Motor jalan kanan 10s lalu kiri 10s");

    // Jalan kanan 10s
    unsigned long startTime = millis();
    while (millis() - startTime < STEPPER_RUNTIME) {
      for (int i = 0; i < 4; i++) {
        stepMotor(i); delay(STEPPER_DELAY);
      }
    }

    // Jalan kiri 10s
    startTime = millis();
    while (millis() - startTime < STEPPER_RUNTIME) {
      for (int i = 3; i >= 0; i--) {
        stepMotor(i); delay(STEPPER_DELAY);
      }
    }

    // Matikan motor agar tidak panas
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, LOW);
    Serial.println("Motor selesai, dinonaktifkan");
  }

  // --- Tampilkan ke LCD ---
  lcd.setCursor(0, 0);
  lcd.print("S:"); lcd.print(tempC, 1); lcd.print((char)223); lcd.print("C     ");
  lcd.setCursor(9, 0);
  lcd.print("SM:"); lcd.print(soilPercent); lcd.print("%  ");

  lcd.setCursor(0, 1);
  if (pumpActive) lcd.print("Pompa: ON       ");
  else lcd.print("Pompa: OFF      ");

  delay(500);
}

void stepMotor(int step) {
  switch (step) {
    case 0:
      digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
      digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW); break;
    case 1:
      digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH);
      digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW); break;
    case 2:
      digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH);
      digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH); break;
    case 3:
      digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
      digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH); break;
  }
}
