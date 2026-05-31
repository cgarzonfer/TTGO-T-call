// CÓDIGO PARA MICROCONTROLADOR ESP32 DE LECTURA DE SONDA

#define BLYNK_TEMPLATE_ID "TMPL5XZ_AmoCs"
#define BLYNK_TEMPLATE_NAME "Quickstart Template"
#define BLYNK_AUTH_TOKEN "dudkcgrZtK_SO-1IgCaskK9SCpwh_WYV"
#define BLYNK_PRINT Serial    
#define BLYNK_HEARTBEAT 30
#define TINY_GSM_MODEM_SIM800

// Incluir librerías necesarias
#include <TinyGsmClient.h>
#include <BlynkSimpleTinyGSM.h>
#include <Wire.h>
#include "utilities.h"
#include <SoftwareSerial.h>

// Variables para lectura de sonda
#define ANALOG_PIN 2
#define RANGE 5000 // Depth measuring range 5000mm
#define VREF 3300 // ADC's reference voltage for the board
#define CURRENT_INIT 4.00 // Current at 0mm (mA)
#define DENSITY_WATER 1
#define PRINT_INTERVAL 1000

// TTGO T-Call pin definitions
#define MODEM_RST            5
#define MODEM_PWKEY          4
#define MODEM_POWER_ON       23
#define MODEM_TX             27
#define MODEM_RX             26
#define I2C_SDA              21
#define I2C_SCL              22

// Heartbeat for slave (ESP32)
int iCount = 0;  // Global var for monitoring
int iLastHeartbeatStatus = LOW;

// Set serial for debug console (to the Serial Monitor, default speed 115200)
#define SerialMon Serial

// Hardware Serial on TTGO Call
#define SerialAT Serial1

// Inicialización de variables
int16_t dataVoltage;
float dataCurrent, depth; // unit: mA
unsigned long timepoint_measure;

// Lectura sensor ultrasonic
SoftwareSerial mySerial(18, 19); // RX, TX
unsigned char data[4] = {};
float distance;

const char apn[]  = "tm";
const char user[] = "";
const char pass[] = "";

TinyGsm modem(SerialAT);

BlynkTimer timer; // Temporizador para sincronizar con la aplicacion

void myTimerEvent()
{
  Blynk.virtualWrite(V5, millis()/1000);
  Blynk.virtualWrite(V4, depth);
  SerialMon.println(millis()/1000);
}

void setup()
{
  // Set console baud rate
  SerialMon.begin(115200);
  delay(10);

  mySerial.begin(9600);
  
  // Heartbeat setup
  pinMode(14, OUTPUT); // Pin 14 as output
  pinMode(27, INPUT); // Pin 27 as input
  digitalWrite(14, LOW); // Init with LOW signal

  // Keep power when running from battery
  Wire.begin(I2C_SDA, I2C_SCL);
  bool isOk = setPowerBoostKeepOn(1);
  SerialMon.println(String("IP5306 KeepOn ") + (isOk ? "OK" : "FAIL"));

  // Set-up modem reset, enable, power pins
  pinMode(MODEM_PWKEY, OUTPUT);
  pinMode(MODEM_RST, OUTPUT);
  pinMode(MODEM_POWER_ON, OUTPUT);

  digitalWrite(MODEM_PWKEY, LOW);
  digitalWrite(MODEM_RST, HIGH);
  digitalWrite(MODEM_POWER_ON, HIGH);

  // Set GSM module baud rate and UART pins
  SerialAT.begin(115200, SERIAL_8N1, MODEM_RX, MODEM_TX);
  delay(3000);

  // Restart takes quite some time
  // To skip it, call init() instead of restart()
  SerialMon.println("Initializing modem...");
  modem.restart();

  String modemInfo = modem.getModemInfo();
  SerialMon.print("Modem: ");
  SerialMon.println(modemInfo);

  // Unlock your SIM card with a PIN
  modem.simUnlock("");

   SerialMon.print("Waiting for network...");
  if (!modem.waitForNetwork(240000L)) {
    SerialMon.println(" fail");
    delay(5000);
    return;
  }
  SerialMon.println(" OK");

  if (modem.isNetworkConnected()) {
    SerialMon.println("Network connected");
  }

  SerialMon.print(F("Connecting to APN: "));
  SerialMon.print(apn);
  if (!modem.gprsConnect(apn, user, pass)) {
    SerialMon.println(" fail");
    delay(5000);
    return;
  }
  SerialMon.println(" OK");

  Blynk.config (modem, BLYNK_AUTH_TOKEN, "lon1.blynk.cloud", 80);
  Blynk.connect();
  timer.setInterval(6000L, myTimerEvent);

  pinMode(ANALOG_PIN, INPUT);
  timepoint_measure = millis();

//set the resolution to 12 bits (0-4096)
analogReadResolution(12);


}

BLYNK_CONNECTED()
{
  SerialMon.println("Blynk Connected");
}


// Lectura de nivel de sonda
void waterLevelSensor(){
  if (millis() - timepoint_measure > PRINT_INTERVAL) {
    timepoint_measure = millis();

    //dataVoltage = analogRead(ANALOG_PIN)/ 4096.0 * VREF;
    //dataCurrent = dataVoltage / 120.0; //Sense Resistor:120ohm
    depth = (analogRead(ANALOG_PIN) - 420) * 1.74;
    //depth = (dataCurrent - CURRENT_INIT) * (RANGE/ DENSITY_WATER / 16.0); //Calculate depth from current readings

    if (depth < 0) 
    {
      depth = 0.0;
    }

    //Serial print results
    Serial.print("depth:");
    Serial.print(depth);
    Serial.println("mm");
  }
}

void heartBeat(){
  if(digitalRead(27) != iLastHeartbeatStatus)
  {//Check if Input Pin 27 is different to iLastHeartbeatStatus
    iLastHeartbeatStatus = digitalRead(27); //Get new iLastHeartbeatStatus
    digitalWrite(14, iLastHeartbeatStatus); //Mirror and answer to master
    Serial.print(iCount); //Print to SerialMonitor
    Serial.print(" - Set Heartbeat to ");
    Serial.println(iLastHeartbeatStatus);
    iCount++; //Increase counter
  }
  delay(200); //Short delay
}

void ultrasonicSensor(){
  do {
    for (int i = 0; i < 4; i++)
    {
      data[i] = mySerial.read();
    }
  } while (mySerial.read() == 0xff);

  mySerial.flush();

  if (data[0] == 0xff)
  {
    int sum;
    sum = (data[0] + data[1] + data[2]) & 0x00FF;
    if (sum == data[3])
    {
      distance = (data[1] << 8) + data[2];
      if (distance > 280)
      {
        Serial.print("distance=");
        Serial.print(distance / 10);
        Serial.println("cm");
      } else
      {
        Serial.println("Below the lower limit");
      }
    } else Serial.println("ERROR");
  }
  delay(150);

}

void loop()
{
  ultrasonicSensor();
  Blynk.run();
  timer.run();
  //heartBeat();

  //waterLevelSensor();
  
}


