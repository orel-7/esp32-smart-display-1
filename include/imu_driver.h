#pragma once
#include <Arduino.h>

struct IMUData {
    bool available = false;
    float ax = 0, ay = 0, az = 1.0f;
    float gx = 0, gy = 0, gz = 0;
    float tiltX = 0;       // -1.0 (left) to +1.0 (right)
    float tiltY = 0;       // -1.0 (up)   to +1.0 (down)
    bool shaken = false;   // True on frame when shake detected
    uint32_t estimatedSteps = 0;
    uint32_t lastMotionMs = 0;
};

extern IMUData imuData;

bool initIMU();
void updateIMU();
void resetStepCounter();
