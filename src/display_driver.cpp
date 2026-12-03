#include "display_driver.h"

LGFX_SmartPin tft;
LGFX_Sprite canvas(&tft);

LGFX_SmartPin::LGFX_SmartPin() {
    {
        auto cfg = _bus_instance.config();
        cfg.spi_host = SPI2_HOST;
        cfg.spi_mode = 0;
        cfg.freq_write = LCD_SPI_FREQ;
        cfg.freq_read  = 16000000;
        cfg.spi_3wire  = true;
        cfg.use_lock   = true;
        cfg.dma_channel = SPI_DMA_CH_AUTO;
        cfg.pin_sclk = LCD_SCK_PIN;
        cfg.pin_mosi = LCD_MOSI_PIN;
        cfg.pin_miso = LCD_MISO_PIN;
        cfg.pin_dc   = LCD_DC_PIN;
        _bus_instance.config(cfg);
        _panel_instance.setBus(&_bus_instance);
    }
    {
        auto cfg = _panel_instance.config();
        cfg.pin_cs           = LCD_CS_PIN;
        cfg.pin_rst          = LCD_RST_PIN;
        cfg.pin_busy         = -1;
        cfg.panel_width      = SCREEN_WIDTH;
        cfg.panel_height     = SCREEN_HEIGHT;
        cfg.offset_x         = 0;
        cfg.offset_y         = 0;
        cfg.offset_rotation  = 0;
        cfg.dummy_read_pixel = 8;
        cfg.dummy_read_bits  = 1;
        cfg.readable         = false;
        cfg.invert           = true;
        cfg.rgb_order        = false;
        cfg.dlen_16bit       = false;
        cfg.bus_shared       = false;
        _panel_instance.config(cfg);
    }
    {
        auto cfg = _light_instance.config();
        cfg.pin_bl      = LCD_BL_PIN;
        cfg.invert      = false;
        cfg.freq        = 44100;
        cfg.pwm_channel = LCD_BL_PWM_CHANNEL;
        _light_instance.config(cfg);
        _panel_instance.setLight(&_light_instance);
    }
    {
        auto cfg = _touch_instance.config();
        cfg.x_min      = 0;
        cfg.x_max      = SCREEN_WIDTH - 1;
        cfg.y_min      = 0;
        cfg.y_max      = SCREEN_HEIGHT - 1;
        cfg.pin_int    = TOUCH_INT_PIN;
        cfg.pin_rst    = TOUCH_RST_PIN;
        cfg.bus_shared = true;
        cfg.offset_rotation = 0;
        cfg.i2c_port   = 0;
        cfg.i2c_addr   = TOUCH_I2C_ADDR;
        cfg.pin_sda    = I2C_SDA_PIN;
        cfg.pin_scl    = I2C_SCL_PIN;
        cfg.freq       = I2C_FREQ;
        _touch_instance.config(cfg);
        _panel_instance.setTouch(&_touch_instance);
    }
    setPanel(&_panel_instance);
}

void initDisplay() {
    tft.init();
    tft.setRotation(0);
    tft.setBrightness(200);
    tft.fillScreen(TFT_BLACK);

    // Allocate 240x240 16-bit sprite in PSRAM for tear-free 60fps UI
    canvas.setColorDepth(16);
    canvas.setPsram(true);
    canvas.createSprite(SCREEN_WIDTH, SCREEN_HEIGHT);
}

void setScreenBrightness(uint8_t level) {
    if (level < 10) level = 10;
    tft.setBrightness(level);
}

void pushCanvas() {
    canvas.pushSprite(0, 0);
}
