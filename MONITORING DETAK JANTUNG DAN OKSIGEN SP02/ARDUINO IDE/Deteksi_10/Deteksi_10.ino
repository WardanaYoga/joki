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

#define tombolBaca 4
#define ledIndikator 15
#define ledAktif 18

const byte RATE_SIZE = 4;
byte rates[RATE_SIZE];
byte rateSpot = 0;
long lastBeat = 0;
float beatsPerMinute;
int beatAvg;

bool sedangMembaca = false;

void setup()
{
  Serial.begin(115200);
  delay(1000);
  Serial.println("Memulai...");

  WiFi.begin(SSID, PASSWORD);
  Serial.print("Menghubungkan ke WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(300);
  }
  Serial.println();
  Serial.print("Terhubung ke WiFi ");
  Serial.println(WiFi.localIP());

  config.api_key = APP_KEY;
  config.database_url = DATABASE_URL;

  if (Firebase.signUp(&config, &auth, "", "")) {
    Serial.println("Firebase signup berhasil");
    Firebase.begin(&config, &auth);
    Firebase.reconnectWiFi(true);
    firebaseTerhubung = true;
  } else {
    Serial.printf("Signup Error: %s\n", config.signer.signupError.message.c_str());
    firebaseTerhubung = false;
  }

  pinMode(tombolBaca, INPUT_PULLUP);
  pinMode(ledIndikator, OUTPUT);
  pinMode(ledAktif, OUTPUT);
  digitalWrite(ledAktif, HIGH);

  Wire.begin(21, 22);
  delay(100);
  lcd.init();
  lcd.backlight();

  if (!particleSensor.begin(Wire, I2C_SPEED_FAST)) {
    Serial.println(F("Sensor tidak ditemukan. Cek kabel dan power."));
    lcd.clear();
    lcd.print("Sensor gagal!");
    while (1);
  }

  particleSensor.setup(); // default setup
  particleSensor.setPulseAmplitudeRed(0x0A);
  particleSensor.setPulseAmplitudeGreen(0);

  lcd.setCursor(0, 0);
  lcd.print("Siap digunakan");
  lcd.setCursor(0, 1);
  lcd.print("Tekan tombol...");
}

void loop()
{
  if (!sedangMembaca && digitalRead(tombolBaca) == LOW)
  {
    Serial.println("Tombol ditekan, mulai pembacaan...");
    lcd.clear();
    lcd.print("Membaca data...");
    sedangMembaca = true;
    delay(500); // debounce
  }

  if (sedangMembaca) {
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

        Serial.print("BPM = ");
        Serial.println(beatAvg);

        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("HR:");
        lcd.print(beatAvg);
        lcd.print(" bpm");

        if (beatAvg < 60) {
          digitalWrite(ledIndikator, HIGH);
          lcd.setCursor(0, 1);
          lcd.print("HR Rendah!");
        } else {
          digitalWrite(ledIndikator, LOW);
          lcd.setCursor(0, 1);
          lcd.print("Normal");
        }

        if (firebaseTerhubung) {
          Firebase.setString(fbdo, "Oxybeat/Detak_Jantung", String(beatAvg));
        } else {
          Serial.println("Firebase belum terhubung");
        }

        sedangMembaca = false; // stop setelah satu deteksi
        delay(3000); // biar bisa baca ulang nanti
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Tekan tombol...");
      }
    }
  }

  delay(10);
}
