#include <Wire.h>

#define BMM150_ADDR 0x13

void writeReg(byte reg, byte val) {
  Wire.beginTransmission(BMM150_ADDR);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

byte readReg(byte reg) {
  Wire.beginTransmission(BMM150_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom(BMM150_ADDR, 1);
  if (Wire.available()) return Wire.read();
  return 0xFF;
}

int16_t read16(byte lowReg) {
  Wire.beginTransmission(BMM150_ADDR);
  Wire.write(lowReg);
  Wire.endTransmission(false);
  Wire.requestFrom(BMM150_ADDR, 2);
  if (Wire.available() >= 2) {
    int16_t low = Wire.read();
    int16_t high = Wire.read();
    return (int16_t)((high << 8) | low);
  }
  return 0;
}

// Simple moving average filter
#define SAMPLES 10
int xBuf[SAMPLES], yBuf[SAMPLES], zBuf[SAMPLES];
int bufIndex = 0;
bool bufFilled = false;

void setup() {
  Serial.begin(115200);
  while (!Serial);
  Wire.begin(21, 22);
  Wire.setClock(100000);
  delay(200);

  // Wake from sleep mode
  writeReg(0x4B, 0x01);
  delay(10);

  byte chipId = readReg(0x40);
  Serial.print("Chip ID: 0x");
  Serial.println(chipId, HEX);

  // Set to normal mode
  writeReg(0x4C, 0x00);
  delay(10);

  // High accuracy repetition settings (reduces noise)
  writeReg(0x51, 0x17); // XY repetitions = 23 (high accuracy)
  writeReg(0x52, 0x52); // Z repetitions = 82 (high accuracy)
  delay(10);

  Serial.println("Reading filtered magnetometer data...\n");
}

void loop() {
  int16_t rawX = read16(0x42) >> 3;
  int16_t rawY = read16(0x44) >> 3;
  int16_t rawZ = read16(0x46) >> 1;

  // Add to circular buffer
  xBuf[bufIndex] = rawX;
  yBuf[bufIndex] = rawY;
  zBuf[bufIndex] = rawZ;
  bufIndex = (bufIndex + 1) % SAMPLES;
  if (bufIndex == 0) bufFilled = true;

  int count = bufFilled ? SAMPLES : bufIndex;
  long sumX = 0, sumY = 0, sumZ = 0;
  for (int i = 0; i < count; i++) {
    sumX += xBuf[i];
    sumY += yBuf[i];
    sumZ += zBuf[i];
  }

  float avgX = (float)sumX / count;
  float avgY = (float)sumY / count;
  float avgZ = (float)sumZ / count;

  Serial.print("Smoothed X: "); Serial.print(avgX, 1);
  Serial.print("  Y: "); Serial.print(avgY, 1);
  Serial.print("  Z: "); Serial.println(avgZ, 1);

  delay(100);
}