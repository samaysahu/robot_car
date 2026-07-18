/*
  MPU-6050 Triple-Axis Accelerometer/Gyroscope test with ESP32
  Uses I2C on separate pins from motor/encoder wiring.

  WIRING
  ------
  MPU-6050 VCC -> ESP32 3.3V
  MPU-6050 GND -> ESP32 GND
  MPU-6050 SCL -> ESP32 GPIO22
  MPU-6050 SDA -> ESP32 GPIO21
  AD0 -> not connected (I2C address defaults to 0x68)

  Requires library: Adafruit MPU6050 (installs Adafruit Unified Sensor + BusIO too)
*/

#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

#define SDA_PIN 21
#define SCL_PIN 22

Adafruit_MPU6050 mpu;

void setup() {
  Serial.begin(115200);
  while (!Serial) delay(10);

  // Start I2C on custom pins
  Wire.begin(SDA_PIN, SCL_PIN);

  Serial.println("Looking for MPU6050...");

  if (!mpu.begin()) {
    Serial.println("MPU6050 not found! Check wiring.");
    while (1) delay(10);
  }

  Serial.println("MPU6050 found!");

  // Optional: configure ranges
  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  delay(100);
}

void loop() {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  Serial.print("Accel X: ");
  Serial.print(a.acceleration.x);
  Serial.print("  Y: ");
  Serial.print(a.acceleration.y);
  Serial.print("  Z: ");
  Serial.print(a.acceleration.z);
  Serial.print(" m/s^2 | ");

  Serial.print("Gyro X: ");
  Serial.print(g.gyro.x);
  Serial.print("  Y: ");
  Serial.print(g.gyro.y);
  Serial.print("  Z: ");
  Serial.print(g.gyro.z);
  Serial.print(" rad/s | ");

  Serial.print("Temp: ");
  Serial.print(temp.temperature);
  Serial.println(" C");

  delay(200);
}