#include <FirebaseESP32.h>
#include <WiFi.h>
#include <Wire.h>
#include "MAX30105.h"
#include "spo2_algorithm.h"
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

#define MAX_BRIGHTNESS 255
#define tombolBaca 4
#define ledIndikator 15
#define ledAktif 18 // Tambahkan LED aktif

#if defined(__AVR_ATmega328P__) || defined(__AVR_ATmega168__)
uint16_t irBuffer[100];
uint16_t redBuffer[100];
#else
uint32_t irBuffer[100];
uint32_t redBuffer[100];
#endif

int32_t bufferLength;
int32_t spo2;
int8_t validSPO2;
int32_t heartRate;
int8_t validHeartRate;

byte pulseLED = 13;
byte readLED = 14;

void setup()
{
  Serial.begin(115200);
  delay(1000); // Biar serial siap
  Serial.println("Memulai...");

  WiFi.begin(SSID, PASSWORD);
  Serial.print("Menghubungkan ke WiFi");
  while (WiFi.status() != WL_CONNECTED){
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

  pinMode(pulseLED, OUTPUT);
  pinMode(readLED, OUTPUT);
  pinMode(ledIndikator, OUTPUT);
  pinMode(ledAktif, OUTPUT); // Atur LED aktif sebagai output
  digitalWrite(ledAktif, HIGH); // Nyalakan LED aktif
  pinMode(tombolBaca, INPUT_PULLUP);

  Wire.begin(21, 22);
  delay(100);
  lcd.init();
  lcd.backlight();
  delay(100);

  if (!particleSensor.begin(Wire, I2C_SPEED_FAST)) {
    Serial.println(F("Sensor tidak ditemukan. Cek kabel dan power."));
    lcd.clear();
    lcd.print("Sensor gagal!");
    while (1);
  }

  byte ledBrightness = 60;
  byte sampleAverage = 4;
  byte ledMode = 2;
  byte sampleRate = 100;
  int pulseWidth = 215;
  int adcRange = 8192;

  particleSensor.setup(ledBrightness, sampleAverage, ledMode, sampleRate, pulseWidth, adcRange);

  Serial.println("Silakan tekan tombol...");
  lcd.setCursor(0, 0);
  lcd.print("Siap digunakan");
  lcd.setCursor(0, 1);
  lcd.print("Tekan tombol...");
}

void loop()
{
  Serial.println("Loop berjalan...");
  if (digitalRead(tombolBaca) == LOW)
  {
    Serial.println("Tombol ditekan, mulai pembacaan...");
    lcd.clear();
    lcd.print("Membaca data...");
    delay(500); // debounce
    ambilDataHRSpO2();
    Serial.println("Selesai. Tekan tombol lagi.\n");
    delay(2000);
  }
  delay(500);
}

void ambilDataHRSpO2()
{
  bufferLength = 100;

  for (byte i = 0 ; i < bufferLength ; i++)
  {
    while (!particleSensor.available())
      particleSensor.check();

    redBuffer[i] = particleSensor.getRed();
    irBuffer[i] = particleSensor.getIR();
    particleSensor.nextSample();
  }

  maxim_heart_rate_and_oxygen_saturation(irBuffer, bufferLength, redBuffer,
                                         &spo2, &validSPO2, &heartRate, &validHeartRate);

  Serial.print("HR: ");
  Serial.print(heartRate);
  Serial.print(" bpm (Valid: ");
  Serial.print(validHeartRate);
  Serial.println(")");

  Serial.print("SpO2: ");
  Serial.print(spo2);
  Serial.print(" % (Valid: ");
  Serial.print(validSPO2);
  Serial.println(")");

  if (spo2 < 95 || heartRate < 60) {
    digitalWrite(ledIndikator, HIGH);  // Nyalakan LED sebagai indikator
    Serial.println("⚠️  Nilai SPO2 atau BPM di bawah normal!");
  } else {
    digitalWrite(ledIndikator, LOW);  // Matikan LED jika normal
  }

  lcd.clear();
  if (validHeartRate && validSPO2)
  {
    lcd.setCursor(0, 0);
    lcd.print("HR:");
    lcd.print(heartRate);
    lcd.print("bpm");

    lcd.setCursor(0, 1);
    lcd.print("Sp02:");
    lcd.print(spo2);
    lcd.print("%");

    if (firebaseTerhubung) {
      Firebase.setString(fbdo, "Oxybeat/Detak_Jantung", String(heartRate));
      Firebase.setString(fbdo, "Oxybeat/SpO2", String(spo2));
    } else {
      Serial.println("Firebase belum terhubung, data tidak dikirim.");
    }
  }
  else
  {
    lcd.print("Data tidak valid");
  }
}
