#pragma once
/**
 * @file board_config.h
 * @brief Centralized hardware configuration for Waveshare ESP32-S3-Touch-LCD-1.28
 *
 * Change pinouts or optional peripheral flags here if using a different
 * ESP32-S3 round display board.
 */

// ============================================================================
// Board & Display Identity
// ============================================================================
#define BOARD_NAME            "Waveshare ESP32-S3-Touch-LCD-1.28"
#define DISPLAY_CONTROLLER    "GC9A01"
#define TOUCH_CONTROLLER      "CST816S"
#define IMU_SENSOR            "QMI8658"

#define SCREEN_WIDTH          240
#define SCREEN_HEIGHT         240
#define SCREEN_CENTER_X       120
#define SCREEN_CENTER_Y       120
#define SCREEN_RADIUS         120

// ============================================================================
// LCD SPI Pins (GC9A01)
// ============================================================================
#define LCD_SCK_PIN           10
#define LCD_MOSI_PIN          11
#define LCD_MISO_PIN          12
#define LCD_CS_PIN            9
#define LCD_DC_PIN            8
#define LCD_RST_PIN           14
#define LCD_BL_PIN            2
#define LCD_BL_PWM_CHANNEL    0
#define LCD_SPI_FREQ          80000000

// ============================================================================
// I2C Bus (Shared by CST816S Touch & QMI8658 IMU)
// ============================================================================
#define I2C_SDA_PIN           6
#define I2C_SCL_PIN           7
#define I2C_FREQ              400000

// Touch (CST816S)
#define TOUCH_RST_PIN         13
#define TOUCH_INT_PIN         5
#define TOUCH_I2C_ADDR        0x15

// IMU (QMI8658)
#define IMU_I2C_ADDR          0x6B

// ============================================================================
// Optional Peripherals (Set to 1 only if hardware is physically present)
// ============================================================================
#define HAS_SPEAKER           0
#define HAS_MIC               0
#define HAS_VIBRATION         0
#define HAS_NFC               0
#define HAS_SD_CARD           0
#define HAS_BATTERY_ADC       0   // Set to 1 and define BAT_ADC_PIN if wired

#if HAS_BATTERY_ADC
  #define BAT_ADC_PIN         1
#endif

// ============================================================================
// Storage & Wi-Fi Defaults
// ============================================================================
#define WIFI_AP_SSID          "SmartPin-Setup"
#define WIFI_AP_PASS          ""          // Open AP for easy phone connection
#define MAX_UPLOAD_FILE_BYTES (2 * 1024 * 1024) // 2MB per image/GIF limit
