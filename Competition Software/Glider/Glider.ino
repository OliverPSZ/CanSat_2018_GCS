//CODE BY IPN CUAUHTÉMOC
#include "RTClib.h"
#include <stdint.h>
#include "SparkFunBME280.h"
#include "Wire.h"
#include "SPI.h"
#include <Wire.h>
#include <HMC5883L.h>
#include <Adafruit_BMP085.h>


RTC_DS3231 rtc;
HMC5883L compass;
Adafruit_BMP085 bmp;
BME280 mySensor;
int COUNT=1, BONUS=0;
float v,t,d,p_m1,p_m2;

void setup()
{
// ds3231
#ifndef ESP8266
while (!Serial);
#endif

  Serial.begin(115200);

  if (! rtc.begin()) {
  }

  if (rtc.lostPower()) {
  }
 

  // Initialize Initialize HMC5883L
  
  if (!compass.begin())
  {
    delay(500);
  }
  compass.setRange(HMC5883L_RANGE_1_3GA);
  compass.setMeasurementMode(HMC5883L_CONTINOUS);
  compass.setDataRate(HMC5883L_DATARATE_30HZ);
  compass.setSamples(HMC5883L_SAMPLES_8);
  compass.setOffset(0, 0);

//bmp180
 
  if (!bmp.begin()) {
  Serial.println("Could not find a valid BMP085 sensor, check wiring!");
  }
  mySensor.settings.commInterface = I2C_MODE;
  mySensor.settings.I2CAddress = 0x76;
  mySensor.settings.runMode = 3;
  mySensor.settings.tStandby = 0;
  mySensor.settings.filter = 0;
  mySensor.settings.tempOverSample = 1;
  mySensor.settings.pressOverSample = 1;
  mySensor.settings.humidOverSample = 1;
  mySensor.begin();

  uint8_t memCounter = 0x80;
  uint8_t tempReadData;
  for(int rowi = 8; rowi < 16; rowi++ )
  {
    for(int coli = 0; coli < 16; coli++ )
    {
      tempReadData = mySensor.readRegister(memCounter);

      memCounter++;
    }
  }

 //Camera
 pinMode(6,OUTPUT);
 pinMode(7,OUTPUT);
 //Buzzer
 pinMode(8,OUTPUT); 
}

void loop()
{
  //Camera
  if(COUNT == 1)
  { 
    digitalWrite(6,HIGH);
  }
     
  else
  {
    digitalWrite(6,LOW);
  }
  if(COUNT%15 == 0 && COUNT>10)
  {
      digitalWrite(7,HIGH);
      delay(50);
      digitalWrite(7,LOW);
      BONUS++;
  }
  
  //rtc
  DateTime now = rtc.now();
  
  //HMC5883L
  Vector norm = compass.readNormalize();
  // Calculate heading
  float heading = atan2(norm.YAxis, norm.XAxis);
  float declinationAngle = (4.0 + (26.0 / 60.0)) / (180 / M_PI);
  heading += declinationAngle;

  // Correct for heading < 0deg and heading > 360deg
  if (heading < 0)
  {
    heading += 2 * PI;
  }

  if (heading > 2 * PI)
  {
    heading -= 2 * PI;
  }

 // Convert to degrees
 float headingDegrees = heading * 180/M_PI; 
 
 //Altitude  
 float Ref = 0;                  // NO SE OLVIDEN DE CAMBIAR LA REFERENCIA DE LA ALTITUD
 int h = bmp.readAltitude()- Ref;

//Software State
 String state;
 if(5<=h<500)
 {
  state = "GLIDER FLIGHT";
 }
 if(h<5)
 {
  state = "RECOVERY";
  digitalWrite(8,HIGH); // buzz yoghurt light xDXdXDxd
 }
 
 //Voltage
 int sensorValue = analogRead(A0);
 //Convert the analog reading (which goes from 0 - 1023) to a voltage (0 - 5v)
 float voltage = sensorValue*(5.0 / 1023.0); 

  //Air speed
  d = (bmp.readPressure())/((287)*(bmp.readTemperature()+273.15));
  p_m1 = (bmp.readPressure())/(1.0062247)/*(1.0027268)*(1.0031214)*/;
  p_m2 = (mySensor.readFloatPressure())/(1.0032214);
  float PD=(p_m2 - p_m1);
  if(PD<0)
  {
   PD=0;
  }
  v =sqrt((2*PD)/(d));
  
  //Telemetry format
  Serial.print("TEAM:6621,");
  Serial.print("GLIDER,");
  Serial.print("TIME:");Serial.print(now.hour(), DEC); Serial.print(":");Serial.print(now.minute(), DEC);Serial.print(":");Serial.print(now.second(), DEC);  Serial.print(",");
  Serial.print("PACKAGE:"); Serial.print(COUNT); Serial.print(",");
  Serial.print(h); Serial.print(",");  //BMP280, checar BMP180
  Serial.print(bmp.readPressure()); Serial.print(",");        //BMP280, checar BMP180
  Serial.print("10");Serial.print(","); //SPEED
  Serial.print(bmp.readTemperature()); Serial.print(",");                //BMP280, checar BMP180
  Serial.print(voltage); Serial.print(",");
  Serial.print(headingDegrees); Serial.print(","); 
  Serial.print(state);Serial.print(",");
  Serial.print("PHOTO:");Serial.print(BONUS);
  Serial.print(p_m1);Serial.print(",");
  Serial.print(p_m2);
  Serial.println();
  COUNT++;
  delay(1000);
}

