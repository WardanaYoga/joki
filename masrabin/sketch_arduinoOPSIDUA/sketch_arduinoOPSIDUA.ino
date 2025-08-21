/* This example demonstrates how to take a standard 3-wire pressure transducer
 *  and read the analog signal, then convert the signal to a readable output and
 *  display it onto an LCD screen.
 *  
 *  Contact Tyler at tylerovens@me.com if you have any questions
 */

#include <Wire.h> //allows communication over i2c devices
#include <LiquidCrystal_I2C.h> //allows interfacing with LCD screens

const int analogPin = A0; //select the analog input pin for the pressure transducer
const int analogValue = 1023; // representasi voltMax pressure transducer (5 V) pada arduino uno 10-bit
const int pressureZero = 102.3; //analog reading of pressure transducer at 0psi
const int pressureMax = 920.7; //analog reading of pressure transducer at 174 psi
const int pressuretransducermaxPSI = 174; //psi value of transducer being used
const int baudRate = 9600; //constant integer to set the baud rate for serial monitor
const int sensorreadDelay = 2000; //constant integer to set the sensor read delay in milliseconds
const int psiToPa = 6894.76;   // Konversi psi ke kPa
const int powerMax = 5.0; // max tegangan pressure transducer

float pressureValue = 0; //variable to store the value coming from the pressure transducer

LiquidCrystal_I2C lcd(0x27, 20, 4); //sets the LCD I2C communication address; format(address, columns, rows)

void setup() //setup routine, runs once when system turned on or reset
{
  lcd.init();
    lcd.backlight();
  Serial.begin(baudRate); //initializes serial communication at set baud rate bits per second
  lcd.begin(20, 4); //initializes the LCD screen
}

void loop() //loop routine runs over and over again forever
{
  float sensorValue = analogRead(analogPin); //reads value from input pin and assigns to variable
  float pressureValue = (((sensorValue-pressureZero)*pressuretransducermaxPSI)/(pressureMax-pressureZero)); //conversion equation to convert analog reading to psi and then to Kpa
  float voltage = (sensorValue/analogValue)*powerMax; // Konversi nilai tegangan menjadi tegangan aktual (dalam volt)
  // Tampilkan tegangan dan tekanan pada layar LCD
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Tegangan (V)");
  lcd.setCursor(0, 1);
  lcd.print(voltage, 1);
  lcd.setCursor(0, 2);
  lcd.print("Tekanan (Psi):");
  lcd.setCursor(0, 3);
  lcd.print(pressureValue, 1);  // Menampilkan 2 desimal
  delay(sensorreadDelay); //delay in milliseconds between read values
}

