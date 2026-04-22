#include "RTClib.h"
#include <stdint.h>
#include "SparkFunBME280.h"
#include "Wire.h"
#include "SPI.h"
#include <Wire.h>
#include <Adafruit_BMP085.h>
#include <Servo.h>


RTC_DS3231 rtc;
Adafruit_BMP085 bmp;
BME280 mySensor;
Servo servoMotor;
int COUNT=1;
int Ref=0;
int h=0;
int c=0;
String Sstate="PRE LAUNCH" ;//initialize LUNCH xD DEPLOYMENT STABILIZE 
int s=0;

void setup()
{
// ds3231
#ifndef ESP8266
  while (!Serial); // for Leonardo/Micro/Zero
#endif
  Serial.begin(115200);
  if (! rtc.begin()) {
    
   }

  if (rtc.lostPower()) {
  }
//bmp180
  if (!bmp.begin()) {
     }
  Ref=bmp.readAltitude();
  
//bmp280
 //For I2C, enable the following and disable the SPI section
  mySensor.settings.commInterface = I2C_MODE;
  mySensor.settings.I2CAddress = 0x76;
  mySensor.settings.runMode = 3; //Normal mode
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
servoMotor.attach(9);
servoMotor.write(0);
delay(500);

pinMode(8,OUTPUT);
}


 
void loop()
{


   
//rtc
DateTime now = rtc.now();
  h=bmp.readAltitude() - Ref;
  if(h<0)
  {
    h=0;
  }
  int sensorValue = analogRead(A0);
  // Convert the analog reading (which goes from 0 - 1023) to a voltage (0 - 5V):
  float voltage = sensorValue * (5.0 / 1023.0);
   
   if (h>10 && c==0)
   {
    Sstate="LAUNCH";
   }

   
   if(h>400)
   {
    c++;
   }

   
   if(s==1)
   {
    Sstate="STABILIZE";
   }
   
    if (h<450 && c>2)
   {
     servoMotor.write(180);
     delay(1000);
     Sstate="DEPLOYMENT";
      if(h<20)
     {
      digitalWrite(8,HIGH);
     }
   }

    //Telemetry format
  Serial.print("TEAM:6621,");
  Serial.print("CONTAINER,");
  Serial.print("TIME:");Serial.print(now.hour(), DEC);Serial.print(":"); Serial.print(now.minute(), DEC);Serial.print(":");Serial.print(now.second(), DEC);  Serial.print(",");
  Serial.print("PACKAGE:");Serial.print(COUNT); Serial.print(",");
  Serial.print(h); Serial.print(",");  //BMP280, checar BMP180 
  Serial.print(bmp.readPressure()); Serial.print(",");        //BMP280, checar BMP180 
  Serial.print("0,"); //SPEED
  Serial.print(bmp.readTemperature()); Serial.print(",");                //BMP280, checar BMP180 
  Serial.print(voltage); Serial.print(",");                  //VOLTAGE
  Serial.print("0,"); Serial.print(",");  //Heading 
  Serial.print(Sstate); Serial.print(","); 
  Serial.print("PHOTO:0");
  Serial.println();
  COUNT++;

  if(h<400 && c>2)
  {
    Serial.end();
  }
   delay(945);
}

