#include <FirebaseESP32.h>
#include <WiFi.h>
#include <Wire.h>
#include "MAX30105.h"
#include "heartRate.h"
#include <LiquidCrystal_I2C.h>

#define SSID "oxybeat"
#define PASSWORD "12345678"
#define APP_KEY "AIzaSyDnWG5CevCRRXBTjDCb1CAl8JN65u84yxs"
#define DATABASE_URL "https://oxybeatv3-default-rtdb.firebaseio.com/"

MAX30105 particleSensor;
LiquidCrystal_I2C lcd(0x27, 16, 2);

FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

bool firebaseTerhubung = false;
bool pengukuranDimulai = false;

#define tombolBaca 4
#define ledIndikator 15
#define ledAktif 18

const byte RATE_SIZE = 4;
byte rates[RATE_SIZE];
byte rateSpot = 0;
long lastBeat = 0;
float beatsPerMinute;
int beatAvg;
unsigned long lastFirebaseSend = 0;

void setup()
{
  Serial.begin(115200);
  delay(1000);

  WiFi.begin(SSID, PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
    Serial.print(".");
  }
  Serial.println("\nWiFi Terhubung");

  config.api_key = APP_KEY;
  config.database_url = DATABASE_URL;

  if (Firebase.signUp(&config, &auth, "", "")) {
    Firebase.begin(&config, &auth);
    Firebase.reconnectWiFi(true);
    firebaseTerhubung = true;
  } else {
    Serial.printf("Firebase error: %s\n", config.signer.signupError.message.c_str());
  }

  pinMode(tombolBaca, INPUT_PULLUP);
  pinMode(ledIndikator, OUTPUT);
  pinMode(ledAktif, OUTPUT);
  digitalWrite(ledAktif, HIGH);

  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();

  if (!particleSensor.begin(Wire, I2C_SPEED_FAST)) {
    lcd.print("Sensor gagal!");
    while (1);
  }

  particleSensor.setup();
  particleSensor.setPulseAmplitudeRed(0x0A);
  particleSensor.setPulseAmplitudeGreen(0);

  lcd.setCursor(0, 0);
  lcd.print("Siap digunakan");
  lcd.setCursor(0, 1);
  lcd.print("Tekan tombol...");
}

void loop()
{
  if (!pengukuranDimulai && digitalRead(tombolBaca) == LOW) {
    pengukuranDimulai = true;
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Mulai ukur BPM");
    delay(1000);
    lcd.clear();
  }

  if (pengukuranDimulai) {
    long irValue = particleSensor.getIR();

    if (checkForBeat(irValue)) {
      long delta = millis() - lastBeat;
      lastBeat = millis();

      beatsPerMinute = 60 / (delta / 1000.0);

      if (beatsPerMinute < 255 && beatsPerMinute > 20) {
        rates[rateSpot++] = (byte)beatsPerMinute;
        rateSpot %= RATE_SIZE;

        beatAvg = 0;
        for (byte x = 0; x < RATE_SIZE; x++)
          beatAvg += rates[x];
        beatAvg /= RATE_SIZE;

        tampilkanBPM(beatAvg);
        kirimFirebase(beatAvg);
      }
    }
  }

  delay(20);
}

void tampilkanBPM(int bpm) {
  lcd.setCursor(0, 0);
  lcd.print("BPM avg:");
  lcd.setCursor(8, 0);
  lcd.print(bpm);
  lcd.print(" bpm");
  String persen = hitungPersentaseBPM(beatAvg);
  lcd.setCursor(0, 1);
  lcd.print("Range: ");
  lcd.print(persen);
  lcd.print("%   "); // Spasi tambahan untuk menghapus sisa karakter sebelumnya

  if (bpm < 60) {
    digitalWrite(ledIndikator, HIGH);
  } else {
    digitalWrite(ledIndikator, LOW);
  }
}

void kirimFirebase(int bpm) {
  if (millis() - lastFirebaseSend > 5000) {
    if (firebaseTerhubung) {
      Firebase.setString(fbdo, "Oxybeat/Detak_Jantung", String(bpm));
    }
    lastFirebaseSend = millis();
  }
}

String hitungPersentaseBPM(int bpm) {
  String persen;

  if (bpm < 60) {
    persen = "< 60";
  } else if (bpm >= 60 && bpm < 65) {
    persen = "60 - 65";
  } else if (bpm >= 65 && bpm < 70) {
    persen = "65 - 70";
  } else if (bpm >= 70 && bpm < 75) {
    persen = "70 - 75";
  } else if (bpm >= 75 && bpm < 80) {
    persen = "75 - 80";
  } else if (bpm >= 80 && bpm < 85) {
    persen = "80 - 85";
  } else if (bpm >= 85 && bpm < 90) {
    persen = "85 - 90";
  } else if (bpm >= 90 && bpm < 95) {
    persen = "90 - 95";
  } else if (bpm >= 95 && bpm <= 100) {
    persen = "95 - 100";
  } else {
    persen = "100"; // BPM di atas 100 dianggap stabil penuh
  }

  return persen;
}
