#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_LSM6DSOX.h>

Adafruit_LSM6DSOX sox;

const float ALPHA = 0.96;
float angle = 0.0;
unsigned long lastTime = 0;

// Gyro bias measured at startup
float gyroBiasY = 0.0;

void calibrateGyroBias() {
  // Sample gyro 200 times while still and average it
  // This measures the resting offset to subtract later
  Serial.println("Calibrating gyro bias - hold still...");
  float sum = 0.0;
  int samples = 200;

  for (int i = 0; i < samples; i++) {
    sensors_event_t accel, gyro, temp;
    sox.getEvent(&accel, &gyro, &temp);
    sum += gyro.gyro.y;
    delay(10);
  }

  gyroBiasY = sum / samples;
  Serial.print("Gyro bias Y: ");
  Serial.println(gyroBiasY);
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);
  delay(1000);

  if (!sox.begin_I2C()) {
    Serial.println("LSM6DSOX not found - check wiring!");
    while (1);
  }

  sox.setAccelRange(LSM6DS_ACCEL_RANGE_2_G);
  sox.setGyroRange(LSM6DS_GYRO_RANGE_250_DPS);
  sox.setAccelDataRate(LSM6DS_RATE_26_HZ);
  sox.setGyroDataRate(LSM6DS_RATE_26_HZ);

  // Calibrate gyro bias before starting
  calibrateGyroBias();

  // Initialise angle from accelerometer
  sensors_event_t accel, gyro, temp;
  sox.getEvent(&accel, &gyro, &temp);
  angle = atan2(accel.acceleration.y, accel.acceleration.z) * 180.0 / PI;
  lastTime = millis();

  Serial.println("Ready. Reading filtered angle...");
}

void loop() {
  sensors_event_t accel, gyro, temp;
  sox.getEvent(&accel, &gyro, &temp);

  unsigned long now = millis();
  float dt = (now - lastTime) / 1000.0;
  lastTime = now;

  float accelAngle = atan2(accel.acceleration.y, accel.acceleration.z) * 180.0 / PI;

  // Subtract bias before integrating
  float gyroRate = (gyro.gyro.y - gyroBiasY) * 180.0 / PI;

  angle = ALPHA * (angle + gyroRate * dt) + (1.0 - ALPHA) * accelAngle;

  Serial.print("Angle: ");
  Serial.print(angle);
  Serial.println(" deg");

  delay(38);
}
