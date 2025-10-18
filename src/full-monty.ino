#include <Wire.h>
#include <RTClib.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BMP280.h>
#include <Adafruit_TSL2561_U.h>

// Initialize sensors
RTC_DS3231 rtc;
Adafruit_BMP280 bmp;
Adafruit_TSL2561_Unified tsl = Adafruit_TSL2561_Unified(TSL2561_ADDR_FLOAT, 12345);

// Pin definitions
const int lightPin = A0;  // TEMT6000 analog light sensor

// Logging interval (milliseconds)
const unsigned long LOG_INTERVAL = 10000;  // 10 seconds
unsigned long lastLogTime = 0;

void setup() {
  Serial.begin(9600);
  pinMode(lightPin, INPUT);
  
  delay(1000);
  
  Serial.println("Cave Data Logger - Dual Light Sensors");
  Serial.println("=====================================");
  
  // Initialize RTC
  if (!rtc.begin()) {
    Serial.println("ERROR: Couldn't find RTC!");
    while (1) delay(10);
  }
  
  // Always set time on upload (will be a few seconds off)
  if (rtc.lostPower()) {
    Serial.println("RTC lost power, setting time...");
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));  // Commented out after first run
  }
  // Initialize BMP280
  if (!bmp.begin(0x76) && !bmp.begin(0x77)) {
    Serial.println("ERROR: Could not find BMP280 sensor!");
    while (1) delay(10);
  }
  
  // Configure BMP280 for weather monitoring
  bmp.setSampling(Adafruit_BMP280::MODE_NORMAL,
                  Adafruit_BMP280::SAMPLING_X2,
                  Adafruit_BMP280::SAMPLING_X16,
                  Adafruit_BMP280::FILTER_X16,
                  Adafruit_BMP280::STANDBY_MS_500);
  
  // Initialize TSL2561
  if (!tsl.begin()) {
    Serial.println("ERROR: Could not find TSL2561 sensor!");
    Serial.println("Check wiring and I2C address");
    while (1) delay(10);
  }
  
  // Configure TSL2561
  tsl.enableAutoRange(true);  // Auto-gain for wide dynamic range
  tsl.setIntegrationTime(TSL2561_INTEGRATIONTIME_402MS);  // Medium resolution & speed
  
  Serial.println("All sensors initialized!");
  Serial.println();
  
  // Display TSL2561 details
  sensor_t sensor;
  tsl.getSensor(&sensor);
  Serial.print("TSL2561: ");
  Serial.print(sensor.min_value); 
  Serial.print(" to ");
  Serial.print(sensor.max_value);
  Serial.println(" lux");
  Serial.println();
  
  // CSV Header
  Serial.println("Timestamp,TEMT6000_Raw,TEMT6000_V,TSL2561_Lux,Temp_C,Pressure_hPa");
  Serial.println("-----------------------------------------------------------------------");
  
  lastLogTime = millis();
}

void loop() {
  unsigned long currentTime = millis();
  
  // Log data at specified interval
  if (currentTime - lastLogTime >= LOG_INTERVAL) {
    lastLogTime = currentTime;
    
    // Get current time
    DateTime now = rtc.now();
    
    // Read TEMT6000 (analog)
    int lightValue = analogRead(lightPin);
    float lightVoltage = lightValue * (3.3 / 1023.0);
    
    // Read TSL2561 (digital)
    sensors_event_t event;
    tsl.getEvent(&event);
    float lux = event.light;
    
    // Read BMP280
    float temperature = bmp.readTemperature();
    float pressure = bmp.readPressure() / 100.0F;
    
    // Output CSV format
    // Timestamp
    Serial.print(now.year(), DEC);
    Serial.print('-');
    if (now.month() < 10) Serial.print('0');
    Serial.print(now.month(), DEC);
    Serial.print('-');
    if (now.day() < 10) Serial.print('0');
    Serial.print(now.day(), DEC);
    Serial.print(' ');
    if (now.hour() < 10) Serial.print('0');
    Serial.print(now.hour(), DEC);
    Serial.print(':');
    if (now.minute() < 10) Serial.print('0');
    Serial.print(now.minute(), DEC);
    Serial.print(':');
    if (now.second() < 10) Serial.print('0');
    Serial.print(now.second(), DEC);
    Serial.print(',');
    
    // TEMT6000 data
    Serial.print(lightValue);
    Serial.print(',');
    Serial.print(lightVoltage, 2);
    Serial.print(',');
    
    // TSL2561 data
    if (event.light) {
      Serial.print(lux, 2);
    } else {
      Serial.print("OVF");  // Overflow - too bright
    }
    Serial.print(',');
    
    // Environmental data
    Serial.print(temperature, 2);
    Serial.print(',');
    Serial.println(pressure, 2);
  }
}