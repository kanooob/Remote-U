#pragma once

#include <coreinit/screen.h>
#include <cstdint>
#include <string>

namespace pr_gfx {

constexpr int kDrcWidth  = 854;
constexpr int kDrcHeight = 480;
constexpr int kTvWidth   = 1280;
constexpr int kTvHeight  = 720;

// Couleurs RGBA8888 (0xRRGGBBAA) pour OSScreenPutPixelEx
inline constexpr uint32_t rgba(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 0xFF) {
    return (static_cast<uint32_t>(r) << 24) |
           (static_cast<uint32_t>(g) << 16) |
           (static_cast<uint32_t>(b) << 8)  |
           static_cast<uint32_t>(a);
}

bool init();
void shutdown();

void beginFrame(OSScreenID screen, uint32_t clearColor);
void endFrame(OSScreenID screen);

void fillRect(OSScreenID screen, int x, int y, int w, int h, uint32_t color);
void drawRectOutline(OSScreenID screen, int x, int y, int w, int h, uint32_t color, int thickness = 1);
void fillRoundedRect(OSScreenID screen, int x, int y, int w, int h, int radius, uint32_t color);
void drawRoundedOutline(OSScreenID screen, int x, int y, int w, int h, int radius, uint32_t color);

void drawText(OSScreenID screen, int x, int y, const std::string& text, uint32_t color, int scale = 2);
void drawTextCentered(OSScreenID screen, int x, int y, int w, int h, const std::string& text, uint32_t color, int scale = 2);
int textWidth(const std::string& text, int scale = 2);

// Utilitaires pour le texte (normalise accents UTF-8 courants vers ASCII lisible)
std::string sanitizeForFont(const std::string& utf8);

} // namespace pr_gfx
