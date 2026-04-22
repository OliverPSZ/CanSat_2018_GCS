#include "I2Cdev.h"
#include "MPU6050.h"
#include "RTClib.h"
#include <Adafruit_BMP085.h>
#include <TinyGPS.h>
#include <SoftwareSerial.h>

#if I2CDEV_IMPLEMENTATION == I2CDEV_ARDUINO_WIRE
    #include "Wire.h"
#endif


MPU6050 accelgyro(0x69); // <-- use for AD0 high

int16_t ax, ay, az;
int16_t gx, gy, gz;


//RTC
RTC_DS1307 RTC;



#define OUTPUT_READABLE_ACCELGYRO



#define LED_PIN 13
bool blinkState = false;


int h;

Adafruit_BMP085 bmp;

//GPS
TinyGPS gps;
SoftwareSerial ss(4, 3);
static void smartdelay(unsigned long ms);
static void print_float(float val, float invalid, int len, int prec);
static void print_int(unsigned long val, unsigned long invalid, int len);
static void print_date(TinyGPS &gps);
static void print_str(const char *str, int len);
String Stage ="Start up";
int start_seconds=0;
void setup() {
    // join I2C bus (I2Cdev library doesn't do this automatically)
    #if I2CDEV_IMPLEMENTATION == I2CDEV_ARDUINO_WIRE
        Wire.begin();
    #elif I2CDEV_IMPLEMENTATION == I2CDEV_BUILTIN_FASTWIRE
        Fastwire::setup(400, true);
    #endif

 
    Serial.begin(9600);


    accelgyro.initialize();



    //Serial.println(accelgyro.testConnection() ? "MPU6050 connection successful" : "MPU6050 connection failed");


   
    RTC.begin();
    if (! RTC.isrunning()) {
      RTC.adjust(DateTime(__DATE__, __TIME__));
    }
    DateTime now = RTC.now(); 
    start_seconds=now.hour()*3600+now.minute()*60+now.second();
    if (!bmp.begin(3)) {
  Serial.println("Could not find a valid BMP085 sensor, check wiring!");
  while (1) {}
  }
 
  h=bmp.readAltitude();

  pinMode(9, OUTPUT);
  digitalWrite(9,LOW);
  pinMode(10, OUTPUT);
  digitalWrite(10,LOW);


//GPS
  ss.begin(9600);  
}

int package_number=1;
int voltage1=0, voltage2=2;
int prevseconds =-3;
float h1=-2, h2=-2, h3=-2, h4=-2;
int c=0;
int d=0;
int e=0;
bool tierra = false;


void loop() {

  float flat, flon;
  unsigned long age, date, time, chars = 0;
  unsigned short sentences = 0, failed = 0;
  DateTime now = RTC.now(); 
  int seconds = (now.hour()*3600+now.second())+now.minute()*60-start_seconds;
  
  float h0 = bmp.readAltitude()-h;
  if(h0<0)
  {
    h0=0;
  }
  if(h0>2.5&&d==0)
  {
    Stage="LAUNCH";
  }
  if (h0<h1&&h1<h2&&h2<h3&&h3<h4)
  {
    Stage="AHS DEPLOYMENT";
  }
  if (Stage=="AHS DEPLOYMENT")
  {
    if (c==0)
    {
       digitalWrite(9,HIGH);
       int uno = map(60, 0, 180, 0, 675);
       analogWrite(A0,uno);
    }
    if (c==3)
    {
      digitalWrite(9,LOW);
      d++;
    }
  }

  
  if (h0<305&&d>0)
  {
    Stage="AHS RELEASEMENT";
    if (e==0)
    {
       digitalWrite(9,HIGH);
       int dos = map(120, 0, 180, 0, 675);
       analogWrite(A0,dos);
    }
    if (e==3)
    {
      digitalWrite(9,LOW);
    }
  }

  if(h0<2.5&&d>0)
  {
    Stage="LANDING";
    digitalWrite(10,HIGH);
    tierra=true;
  }



  
  
  if (seconds!=prevseconds&&tierra==false)
  {
    smartdelay(0);
    accelgyro.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);
    gps.f_get_position(&flat, &flon, &age);

    Serial.print(3162); Serial.print(",");
    
    Serial.print(seconds, DEC); Serial.print(",");
    Serial.print(package_number); Serial.print(",");
    Serial.print(h0); Serial.print(",");
    Serial.print(bmp.readPressure()); Serial.print(",");
    Serial.print(bmp.readTemperature()); Serial.print(",");
    Serial.print(analogRead(A2)*5/1023); Serial.print(",");
    Serial.print(analogRead(A1)*5/1023); Serial.print(",");
    print_date(gps); Serial.print(",");
    print_float(flat, TinyGPS::GPS_INVALID_F_ANGLE, 10, 6); Serial.print(",");
    print_float(flon, TinyGPS::GPS_INVALID_F_ANGLE, 11, 6); Serial.print(",");
    print_float(gps.f_altitude(), TinyGPS::GPS_INVALID_F_ALTITUDE, 7, 2); Serial.print(",");
    print_int(gps.satellites(), TinyGPS::GPS_INVALID_SATELLITES, 5);  Serial.print(",");
    #ifdef OUTPUT_READABLE_ACCELGYRO
  // display tab-separated accel/gyro x/y/z values
        Serial.print(ax); Serial.print(",");
        Serial.print(ay); Serial.print(",");
        Serial.print(az); Serial.print(",");
        Serial.print(gx); Serial.print(",");
        Serial.print(gy); Serial.print(",");
        Serial.print(gz); Serial.print(",");
    #endif

    #ifdef OUTPUT_BINARY_ACCELGYRO
        Serial.write((uint8_t)(ax >> 8)); Serial.write((uint8_t)(ax & 0xFF));
        Serial.write((uint8_t)(ay >> 8)); Serial.write((uint8_t)(ay & 0xFF));
        Serial.write((uint8_t)(az >> 8)); Serial.write((uint8_t)(az & 0xFF));
        Serial.write((uint8_t)(gx >> 8)); Serial.write((uint8_t)(gx & 0xFF));
        Serial.write((uint8_t)(gy >> 8)); Serial.write((uint8_t)(gy & 0xFF));
        Serial.write((uint8_t)(gz >> 8)); Serial.write((uint8_t)(gz & 0xFF));
    #endif

    Serial.print(Stage); Serial.print(",");
    Serial.print("Camera"); Serial.print(",");
    Serial.println(pow((((float)analogRead(A3) - 264.0) / 85.6814), 3.36814)*0.44704); 
    

    // blink LED to indicate activity
    blinkState = !blinkState;
    digitalWrite(LED_PIN, blinkState);
    if (Stage=="AHS DEPLOYMENT")
    {
      c++;
    }
    if (Stage=="AHS RELEASEMENT")
    {
      e++;
    }
    
    package_number++;
    
    
  }
  prevseconds=seconds;

  
    
    h4=h3;
    h3=h2;
    h2=h1;
    h1=h0;


  
  delay(100);
}












////////////////////////////////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////////////



















static void smartdelay(unsigned long ms)
{
  unsigned long start = millis();
  do 
  {
    while (ss.available())
      gps.encode(ss.read());
  } while (millis() - start < ms);
}

static void print_float(float val, float invalid, int len, int prec)
{
  if (val == invalid)
  {
    while (len-- > 1)
      Serial.print('*');
    Serial.print(' ');
  }
  else
  {
    Serial.print(val, prec);
    int vi = abs((int)val);
    int flen = prec + (val < 0.0 ? 2 : 1); // . and -
    flen += vi >= 1000 ? 4 : vi >= 100 ? 3 : vi >= 10 ? 2 : 1;
    for (int i=flen; i<len; ++i)
      Serial.print(' ');
  }
  smartdelay(0);
}

static void print_int(unsigned long val, unsigned long invalid, int len)
{
  char sz[32];
  if (val == invalid)
    strcpy(sz, "*******");
  else
    sprintf(sz, "%ld", val);
  sz[len] = 0;
  for (int i=strlen(sz); i<len; ++i)
    sz[i] = ' ';
  if (len > 0) 
    sz[len-1] = ' ';
  Serial.print(sz);
  smartdelay(0);
}

static void print_date(TinyGPS &gps)
{
  int year;
  byte month, day, hour, minute, second, hundredths;
  unsigned long age;
  gps.crack_datetime(&year, &month, &day, &hour, &minute, &second, &hundredths, &age);
  if (age == TinyGPS::GPS_INVALID_AGE)
    Serial.print("********** ******** ");
  else
  {
    char sz[32];
    sprintf(sz, "%02d/%02d/%02d %02d:%02d:%02d ",
        month, day, year, hour, minute, second);
    Serial.print(sz);
  }
  print_int(age, TinyGPS::GPS_INVALID_AGE, 5);
  smartdelay(0);
}

static void print_str(const char *str, int len)
{
  int slen = strlen(str);
  for (int i=0; i<len; ++i)
    Serial.print(i<slen ? str[i] : ' ');
  smartdelay(0);
}
