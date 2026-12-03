#pragma once
#include <Arduino.h>
#include <vector>

enum ScreenID {
    SCREEN_HOME = 0,
    SCREEN_MENU,
    SCREEN_NOW,
    SCREEN_BIZCARD,
    SCREEN_TIMER,
    SCREEN_CALC,
    SCREEN_FOCUS,
    SCREEN_STEPS,
    SCREEN_GAMES_MENU,
    SCREEN_GAME_RAYCAST,
    SCREEN_GAME_REACTION,
    SCREEN_GAME_SNAKE,
    SCREEN_GAME_MAZE,
    SCREEN_GAME_SPACE,
    SCREEN_GAME_SECRET,
    SCREEN_SETTINGS,
    SCREEN_ABOUT,
    SCREEN_WIFI_SETUP
};

enum ThemeID {
    THEME_ROBOT = 0,
    THEME_SPACESHIP,
    THEME_PIXEL_CAT,
    THEME_RETRO_GAME,
    THEME_COUNT
};

struct ThemePalette {
    const char* name;
    uint16_t bg;
    uint16_t surface;
    uint16_t accent;
    uint16_t accent2;
    uint16_t text;
    uint16_t muted;
};

struct BizProfile {
    String label;      // e.g. "Personal", "Event", "Funny"
    String name;
    String tagline;
    String url;
    uint8_t iconId;    // 0..3
};

struct MediaItem {
    String filename;   // e.g. "/media/pic1.jpg" or ".gif"
    uint16_t durationSec;
    bool isDefault;
};

struct AppConfig {
    uint8_t brightness = 200;       // 20..255
    uint8_t animSpeed = 2;          // 1=Slow, 2=Normal, 3=Fast
    uint16_t screenTimeoutSec = 30; // 0=Never, 15, 30, 60
    bool powerSave = false;
    ThemeID theme = THEME_ROBOT;
    uint8_t activeBizProfile = 0;
    String wifiSsid = "";
    String wifiPass = "";
    uint16_t focusMinutes = 25;
    uint16_t standReminderMin = 45;
};

extern AppConfig appConfig;
extern BizProfile bizProfiles[3];
extern std::vector<MediaItem> mediaPlaylist;
extern ScreenID currentScreen;
extern bool brightnessOverlayOpen;
extern uint32_t lastInteractionMs;
extern bool screenAsleep;

const ThemePalette& getTheme();
void initAppState();
void saveConfig();
void loadConfig();
void resetConfigDefaults();
void refreshMediaPlaylist();
void saveMediaPlaylist();
