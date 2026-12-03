#include "imu_driver.h"
#include "board_config.h"
#include <Wire.h>
#include <math.h>

IMUData imuData;

// QMI8658 Registers
#define QMI8658_WHO_AM_I    0x00
#define QMI8658_CTRL1       0x02
#define QMI8658_CTRL2       0x03
#define QMI8658_CTRL3       0x04
#define QMI8658_CTRL7       0x08
#define QMI8658_AX_L        0x35

static void writeReg(uint8_t reg, uint8_t val) {
    Wire.beginTransmission(IMU_I2C_ADDR);
    Wire.write(reg);
    Wire.write(val);
    Wire.endTransmission();
}

static uint8_t readReg(uint8_t reg) {
    Wire.beginTransmission(IMU_I2C_ADDR);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0) return 0;
    Wire.requestFrom((uint8_t)IMU_I2C_ADDR, (uint8_t)1);
    return Wire.available() ? Wire.read() : 0;
}

bool initIMU() {
    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN, I2C_FREQ);
    uint8_t who = readReg(QMI8658_WHO_AM_I);
    if (who != 0x05) {
        imuData.available = false;
        return false;
    }
    writeReg(QMI8658_CTRL1, 0x60); // Address auto-increment
    writeReg(QMI8658_CTRL2, 0x23); // Accel: +/-8g, 1000Hz
    writeReg(QMI8658_CTRL3, 0x53); // Gyro: +/-512dps, 1000Hz
    writeReg(QMI8658_CTRL7, 0x03); // Enable Accel + Gyro
    imuData.available = true;
    imuData.lastMotionMs = millis();
    return true;
}

void resetStepCounter() {
    imuData.estimatedSteps = 0;
}

void updateIMU() {
    if (!imuData.available) return;
    static uint32_t lastRead = 0;
    uint32_t now = millis();
    if (now - lastRead < 20) return; // 50Hz polling
    lastRead = now;

    Wire.beginTransmission(IMU_I2C_ADDR);
    Wire.write(QMI8658_AX_L);
    if (Wire.endTransmission(false) != 0) return;
    if (Wire.requestFrom((uint8_t)IMU_I2C_ADDR, (uint8_t)12) < 12) return;

    int16_t rawAx = (int16_t)(Wire.read() | (Wire.read() << 8));
    int16_t rawAy = (int16_t)(Wire.read() | (Wire.read() << 8));
    int16_t rawAz = (int16_t)(Wire.read() | (Wire.read() << 8));
    int16_t rawGx = (int16_t)(Wire.read() | (Wire.read() << 8));
    int16_t rawGy = (int16_t)(Wire.read() | (Wire.read() << 8));
    int16_t rawGz = (int16_t)(Wire.read() | (Wire.read() << 8));

    // +/-8g -> 4096 LSB/g, +/-512dps -> 64 LSB/dps
    imuData.ax = rawAx / 4096.0f;
    imuData.ay = rawAy / 4096.0f;
    imuData.az = rawAz / 4096.0f;
    imuData.gx = rawGx / 64.0f;
    imuData.gy = rawGy / 64.0f;
    imuData.gz = rawGz / 64.0f;

    // Smooth tilt
    float tx = constrain(imuData.ax * 1.4f, -1.0f, 1.0f);
    float ty = constrain(imuData.ay * 1.4f, -1.0f, 1.0f);
    imuData.tiltX = imuData.tiltX * 0.7f + tx * 0.3f;
    imuData.tiltY = imuData.tiltY * 0.7f + ty * 0.3f;

    float mag = sqrtf(imuData.ax * imuData.ax + imuData.ay * imuData.ay + imuData.az * imuData.az);

    // Motion & Shake detection
    static uint32_t lastShakeMs = 0;
    imuData.shaken = false;
    if (mag > 2.2f && (now - lastShakeMs > 600)) {
        imuData.shaken = true;
        lastShakeMs = now;
    }

    if (fabsf(mag - 1.0f) > 0.12f || fabsf(imuData.gx) > 15.0f) {
        imuData.lastMotionMs = now;
    }

    // Simple peak-based estimated step counter
    static bool stepHigh = false;
    static uint32_t lastStepMs = 0;
    if (mag > 1.25f && !stepHigh && (now - lastStepMs > 280)) {
        stepHigh = true;
        imuData.estimatedSteps++;
        lastStepMs = now;
    } else if (mag < 1.08f) {
        stepHigh = false;
    }
}
