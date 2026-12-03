#include <LittleFS.h>
#include "media_player.h"
#include "app_state.h"
#include "display_driver.h"
#include <AnimatedGIF.h>

static AnimatedGIF gif;
static File gifFile;
static int currentIdx = -1; // -1 = Built-in Animated Character
static uint32_t mediaStartMs = 0;
static bool gifOpen = false;

static void* gifOpenFile(const char* fname, int32_t* pSize) {
    gifFile = LittleFS.open(fname, "r");
    if (gifFile) {
        *pSize = gifFile.size();
        return (void*)&gifFile;
    }
    return nullptr;
}

static void gifCloseFile(void* pHandle) {
    File* f = static_cast<File*>(pHandle);
    if (f && *f) f->close();
}

static int32_t gifReadFile(GIFFILE* pFile, uint8_t* pBuf, int32_t iLen) {
    File* f = static_cast<File*>(pFile->fHandle);
    if (!f) return 0;
    int32_t r = f->read(pBuf, iLen);
    pFile->iPos += r;
    return r;
}

static int32_t gifSeekFile(GIFFILE* pFile, int32_t iPosition) {
    File* f = static_cast<File*>(pFile->fHandle);
    if (!f) return 0;
    f->seek(iPosition);
    pFile->iPos = iPosition;
    return iPosition;
}

static void gifDraw(GIFDRAW* pDraw) {
    uint16_t* lineBuf = (uint16_t*)alloca(pDraw->iWidth * sizeof(uint16_t));
    uint8_t* s = pDraw->pPixels;
    uint16_t* usPalette = pDraw->pPalette;
    int y = pDraw->iY + pDraw->y;
    int xOff = (SCREEN_WIDTH - gif.getCanvasWidth()) / 2 + pDraw->iX;
    int yOff = (SCREEN_HEIGHT - gif.getCanvasHeight()) / 2 + y;
    if (yOff < 0 || yOff >= SCREEN_HEIGHT) return;

    for (int x = 0; x < pDraw->iWidth; x++) {
        lineBuf[x] = usPalette[s[x]];
    }
    canvas.pushImage(xOff, yOff, pDraw->iWidth, 1, lineBuf);
}

void initMediaPlayer() {
    gif.begin(BIG_ENDIAN_PIXELS);
    currentIdx = mediaPlaylist.empty() ? -1 : 0;
    mediaStartMs = millis();
}

static void closeGifIfOpen() {
    if (gifOpen) {
        gif.close();
        gifOpen = false;
    }
}

void nextMediaItem() {
    closeGifIfOpen();
    int total = (int)mediaPlaylist.size();
    if (total == 0) { currentIdx = -1; return; }
    currentIdx++;
    if (currentIdx >= total) currentIdx = -1; // cycle back to character
    mediaStartMs = millis();
}

void prevMediaItem() {
    closeGifIfOpen();
    int total = (int)mediaPlaylist.size();
    if (total == 0) { currentIdx = -1; return; }
    currentIdx--;
    if (currentIdx < -1) currentIdx = total - 1;
    mediaStartMs = millis();
}

int getCurrentMediaIndex() {
    return currentIdx;
}

bool renderCurrentMediaFrame() {
    if (currentIdx < 0 || currentIdx >= (int)mediaPlaylist.size()) {
        return false;
    }

    const MediaItem& item = mediaPlaylist[currentIdx];
    if (item.durationSec > 0 && (millis() - mediaStartMs > (uint32_t)item.durationSec * 1000UL)) {
        if (mediaPlaylist.size() > 1) {
            nextMediaItem();
            if (currentIdx < 0) return false;
        }
    }

    String lower = item.filename;
    lower.toLowerCase();

    if (lower.endsWith(".gif")) {
        if (!gifOpen) {
            if (gif.open(item.filename.c_str(), gifOpenFile, gifCloseFile, gifReadFile, gifSeekFile, gifDraw)) {
                gifOpen = true;
            } else {
                return false;
            }
        }
        int delayMs = 0;
        if (!gif.playFrame(false, &delayMs)) {
            gif.reset();
        }
        return true;
    } else if (lower.endsWith(".jpg") || lower.endsWith(".jpeg")) {
        closeGifIfOpen();
        canvas.drawJpgFile(LittleFS, item.filename.c_str(), 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
        return true;
    } else if (lower.endsWith(".png")) {
        closeGifIfOpen();
        canvas.drawPngFile(LittleFS, item.filename.c_str(), 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
        return true;
    }
    return false;
}
