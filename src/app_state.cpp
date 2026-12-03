#include "app_state.h"
#include <LittleFS.h>
#include <ArduinoJson.h>

AppConfig appConfig;
BizProfile bizProfiles[3];
std::vector<MediaItem> mediaPlaylist;
ScreenID currentScreen = SCREEN_HOME;
bool brightnessOverlayOpen = false;
uint32_t lastInteractionMs = 0;
bool screenAsleep = false;

static const ThemePalette THEMES[THEME_COUNT] = {
    // THEME_ROBOT: Apple Titanium & Electric Cyan
    { "Robot",     0x0841, 0x18E3, 0x07FF, 0x051D, 0xFFFF, 0x8410 },
    // THEME_SPACESHIP: Deep Space & Nebula Violet/Amber
    { "Spaceship", 0x0003, 0x10A5, 0xFD20, 0x781F, 0xFFFF, 0x7BEF },
    // THEME_PIXEL_CAT: Warm Obsidian & Coral Pink
    { "Pixel Cat", 0x1082, 0x2124, 0xF8B2, 0xFFE0, 0xFFFF, 0x9CD3 },
    // THEME_RETRO_GAME: GameBoy / Arcade Phosphor
    { "Retro",     0x0000, 0x18C3, 0x07E0, 0xFFE0, 0xFFFF, 0x7BEF }
};

const ThemePalette& getTheme() {
    uint8_t idx = (uint8_t)appConfig.theme;
    if (idx >= THEME_COUNT) idx = 0;
    return THEMES[idx];
}

void initAppState() {
    if (!LittleFS.begin(true)) {
        Serial.println("[FS] LittleFS mount failed!");
    } else {
        if (!LittleFS.exists("/media")) {
            LittleFS.mkdir("/media");
        }
    }

    // Default Business Card profiles
    bizProfiles[0] = { "Personal", "SmartPin User", "Maker & Explorer", "https://github.com", 0 };
    bizProfiles[1] = { "Event",    "Tech Meetup",   "Let's connect!",   "https://linkedin.com", 1 };
    bizProfiles[2] = { "Funny",    "Powered by",    "Coffee & ESP32-S3","https://xkcd.com", 2 };

    loadConfig();
    refreshMediaPlaylist();
    lastInteractionMs = millis();
}

void loadConfig() {
    if (!LittleFS.exists("/config.json")) {
        saveConfig();
        return;
    }
    File f = LittleFS.open("/config.json", "r");
    if (!f) return;

    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, f);
    f.close();
    if (err) return;

    appConfig.brightness       = doc["brightness"] | 200;
    appConfig.animSpeed        = doc["animSpeed"] | 2;
    appConfig.screenTimeoutSec = doc["screenTimeoutSec"] | 30;
    appConfig.powerSave        = doc["powerSave"] | false;
    appConfig.theme            = (ThemeID)(doc["theme"] | 0);
    appConfig.activeBizProfile = doc["activeBizProfile"] | 0;
    appConfig.wifiSsid         = doc["wifiSsid"] | "";
    appConfig.wifiPass         = doc["wifiPass"] | "";
    appConfig.focusMinutes     = doc["focusMinutes"] | 25;
    appConfig.standReminderMin = doc["standReminderMin"] | 45;

    if (doc["biz"].is<JsonArray>()) {
        JsonArray arr = doc["biz"].as<JsonArray>();
        for (int i = 0; i < 3 && i < (int)arr.size(); i++) {
            bizProfiles[i].label   = arr[i]["label"]   | bizProfiles[i].label;
            bizProfiles[i].name    = arr[i]["name"]    | bizProfiles[i].name;
            bizProfiles[i].tagline = arr[i]["tagline"] | bizProfiles[i].tagline;
            bizProfiles[i].url     = arr[i]["url"]     | bizProfiles[i].url;
            bizProfiles[i].iconId  = arr[i]["iconId"]  | i;
        }
    }
}

void saveConfig() {
    JsonDocument doc;
    doc["brightness"]       = appConfig.brightness;
    doc["animSpeed"]        = appConfig.animSpeed;
    doc["screenTimeoutSec"] = appConfig.screenTimeoutSec;
    doc["powerSave"]        = appConfig.powerSave;
    doc["theme"]            = (int)appConfig.theme;
    doc["activeBizProfile"] = appConfig.activeBizProfile;
    doc["wifiSsid"]         = appConfig.wifiSsid;
    doc["wifiPass"]         = appConfig.wifiPass;
    doc["focusMinutes"]     = appConfig.focusMinutes;
    doc["standReminderMin"] = appConfig.standReminderMin;

    JsonArray arr = doc["biz"].to<JsonArray>();
    for (int i = 0; i < 3; i++) {
        JsonObject o = arr.add<JsonObject>();
        o["label"]   = bizProfiles[i].label;
        o["name"]    = bizProfiles[i].name;
        o["tagline"] = bizProfiles[i].tagline;
        o["url"]     = bizProfiles[i].url;
        o["iconId"]  = bizProfiles[i].iconId;
    }

    File f = LittleFS.open("/config.json", "w");
    if (f) {
        serializeJson(doc, f);
        f.close();
    }
}

void resetConfigDefaults() {
    appConfig = AppConfig();
    saveConfig();
}

void refreshMediaPlaylist() {
    mediaPlaylist.clear();
    if (LittleFS.exists("/playlist.json")) {
        File f = LittleFS.open("/playlist.json", "r");
        if (f) {
            JsonDocument doc;
            if (!deserializeJson(doc, f) && doc.is<JsonArray>()) {
                for (JsonObject o : doc.as<JsonArray>()) {
                    String fn = o["file"] | "";
                    if (fn.length() > 0 && LittleFS.exists(fn)) {
                        MediaItem item;
                        item.filename = fn;
                        item.durationSec = o["dur"] | 5;
                        item.isDefault = o["def"] | false;
                        mediaPlaylist.push_back(item);
                    }
                }
            }
            f.close();
        }
    }
}

void saveMediaPlaylist() {
    JsonDocument doc;
    JsonArray arr = doc.to<JsonArray>();
    for (auto& m : mediaPlaylist) {
        JsonObject o = arr.add<JsonObject>();
        o["file"] = m.filename;
        o["dur"]  = m.durationSec;
        o["def"]  = m.isDefault;
    }
    File f = LittleFS.open("/playlist.json", "w");
    if (f) {
        serializeJson(doc, f);
        f.close();
    }
}
