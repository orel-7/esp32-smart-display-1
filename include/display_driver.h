#pragma once
#include <LovyanGFX.hpp>
#include "board_config.h"

class LGFX_SmartPin : public lgfx::LGFX_Device {
    lgfx::Panel_GC9A01 _panel_instance;
    lgfx::Bus_SPI      _bus_instance;
    lgfx::Light_PWM    _light_instance;
    lgfx::Touch_CST816S _touch_instance;

public:
    LGFX_SmartPin();
};

extern LGFX_SmartPin tft;
extern LGFX_Sprite canvas;

void initDisplay();
void setScreenBrightness(uint8_t level); // 10..255
void pushCanvas();
