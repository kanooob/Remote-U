#include "gfx.h"

#include <algorithm>
#include <cctype>
#include <coreinit/cache.h>
#include <coreinit/memdefaultheap.h>
#include <cstring>

namespace pr_gfx {

namespace {

void* gTvBuffer = nullptr;
void* gDrcBuffer = nullptr;
size_t gTvSize = 0;
size_t gDrcSize = 0;

// Police bitmap 5x7 compacte (ASCII 32..126) pour rendu net sans dependance FreeType.
struct Glyph {
    char ch;
    uint8_t cols[5];
};

// Encodage : chaque octet represente une colonne (bit 0 = haut, bit 6 = bas).
constexpr Glyph kFont[] = {
    {' ', {0x00,0x00,0x00,0x00,0x00}},
    {'!', {0x00,0x00,0x5F,0x00,0x00}},
    {'"', {0x00,0x07,0x00,0x07,0x00}},
    {'#', {0x14,0x7F,0x14,0x7F,0x14}},
    {'%', {0x23,0x13,0x08,0x64,0x62}},
    {'&', {0x36,0x49,0x55,0x22,0x50}},
    {'\'',{0x00,0x05,0x03,0x00,0x00}},
    {'(', {0x00,0x1C,0x22,0x41,0x00}},
    {')', {0x00,0x41,0x22,0x1C,0x00}},
    {'*', {0x14,0x08,0x3E,0x08,0x14}},
    {'+', {0x08,0x08,0x3E,0x08,0x08}},
    {',', {0x00,0x50,0x30,0x00,0x00}},
    {'-', {0x08,0x08,0x08,0x08,0x08}},
    {'.', {0x00,0x60,0x60,0x00,0x00}},
    {'/', {0x20,0x10,0x08,0x04,0x02}},
    {'0', {0x3E,0x51,0x49,0x45,0x3E}},
    {'1', {0x00,0x42,0x7F,0x40,0x00}},
    {'2', {0x42,0x61,0x51,0x49,0x46}},
    {'3', {0x21,0x41,0x45,0x4B,0x31}},
    {'4', {0x18,0x14,0x12,0x7F,0x10}},
    {'5', {0x27,0x45,0x45,0x45,0x39}},
    {'6', {0x3C,0x4A,0x49,0x49,0x30}},
    {'7', {0x01,0x71,0x09,0x05,0x03}},
    {'8', {0x36,0x49,0x49,0x49,0x36}},
    {'9', {0x06,0x49,0x49,0x29,0x1E}},
    {':', {0x00,0x36,0x36,0x00,0x00}},
    {';', {0x00,0x56,0x36,0x00,0x00}},
    {'<', {0x08,0x14,0x22,0x41,0x00}},
    {'=', {0x14,0x14,0x14,0x14,0x14}},
    {'>', {0x00,0x41,0x22,0x14,0x08}},
    {'?', {0x02,0x01,0x51,0x09,0x06}},
    {'@', {0x32,0x49,0x79,0x41,0x3E}},
    {'A', {0x7E,0x11,0x11,0x11,0x7E}},
    {'B', {0x7F,0x49,0x49,0x49,0x36}},
    {'C', {0x3E,0x41,0x41,0x41,0x22}},
    {'D', {0x7F,0x41,0x41,0x22,0x1C}},
    {'E', {0x7F,0x49,0x49,0x49,0x41}},
    {'F', {0x7F,0x09,0x09,0x09,0x01}},
    {'G', {0x3E,0x41,0x49,0x49,0x7A}},
    {'H', {0x7F,0x08,0x08,0x08,0x7F}},
    {'I', {0x00,0x41,0x7F,0x41,0x00}},
    {'J', {0x20,0x40,0x41,0x3F,0x01}},
    {'K', {0x7F,0x08,0x14,0x22,0x41}},
    {'L', {0x7F,0x40,0x40,0x40,0x40}},
    {'M', {0x7F,0x02,0x0C,0x02,0x7F}},
    {'N', {0x7F,0x04,0x08,0x10,0x7F}},
    {'O', {0x3E,0x41,0x41,0x41,0x3E}},
    {'P', {0x7F,0x09,0x09,0x09,0x06}},
    {'Q', {0x3E,0x41,0x51,0x21,0x5E}},
    {'R', {0x7F,0x09,0x19,0x29,0x46}},
    {'S', {0x46,0x49,0x49,0x49,0x31}},
    {'T', {0x01,0x01,0x7F,0x01,0x01}},
    {'U', {0x3F,0x40,0x40,0x40,0x3F}},
    {'V', {0x1F,0x20,0x40,0x20,0x1F}},
    {'W', {0x3F,0x40,0x38,0x40,0x3F}},
    {'X', {0x63,0x14,0x08,0x14,0x63}},
    {'Y', {0x07,0x08,0x70,0x08,0x07}},
    {'Z', {0x61,0x51,0x49,0x45,0x43}},
    {'[', {0x00,0x7F,0x41,0x41,0x00}},
    {'\\',{0x02,0x04,0x08,0x10,0x20}},
    {']', {0x00,0x41,0x41,0x7F,0x00}},
    {'^', {0x04,0x02,0x01,0x02,0x04}},
    {'_', {0x40,0x40,0x40,0x40,0x40}},
    {'a', {0x20,0x54,0x54,0x54,0x78}},
    {'b', {0x7F,0x48,0x44,0x44,0x38}},
    {'c', {0x38,0x44,0x44,0x44,0x20}},
    {'d', {0x38,0x44,0x44,0x48,0x7F}},
    {'e', {0x38,0x54,0x54,0x54,0x18}},
    {'f', {0x08,0x7E,0x09,0x01,0x02}},
    {'g', {0x0C,0x52,0x52,0x52,0x3E}},
    {'h', {0x7F,0x08,0x04,0x04,0x78}},
    {'i', {0x00,0x44,0x7D,0x40,0x00}},
    {'j', {0x20,0x40,0x44,0x3D,0x00}},
    {'k', {0x7F,0x10,0x28,0x44,0x00}},
    {'l', {0x00,0x41,0x7F,0x40,0x00}},
    {'m', {0x7C,0x04,0x18,0x04,0x78}},
    {'n', {0x7C,0x08,0x04,0x04,0x78}},
    {'o', {0x38,0x44,0x44,0x44,0x38}},
    {'p', {0x7C,0x14,0x14,0x14,0x08}},
    {'q', {0x08,0x14,0x14,0x18,0x7C}},
    {'r', {0x7C,0x08,0x04,0x04,0x08}},
    {'s', {0x48,0x54,0x54,0x54,0x20}},
    {'t', {0x04,0x3F,0x44,0x40,0x20}},
    {'u', {0x3C,0x40,0x40,0x20,0x7C}},
    {'v', {0x1C,0x20,0x40,0x20,0x1C}},
    {'w', {0x3C,0x40,0x30,0x40,0x3C}},
    {'x', {0x44,0x28,0x10,0x28,0x44}},
    {'y', {0x0C,0x50,0x50,0x50,0x3C}},
    {'z', {0x44,0x64,0x54,0x4C,0x44}},
    {'|', {0x00,0x00,0x7F,0x00,0x00}},
};

const uint8_t* findGlyph(char c) {
    for (const auto& g : kFont) {
        if (g.ch == c) return g.cols;
    }
    return kFont[0].cols;
}

inline int screenWidth(OSScreenID screen) {
    return (screen == SCREEN_DRC) ? kDrcWidth : kTvWidth;
}

inline int screenHeight(OSScreenID screen) {
    return (screen == SCREEN_DRC) ? kDrcHeight : kTvHeight;
}

inline void putPixelSafe(OSScreenID screen, int x, int y, uint32_t color) {
    if (x < 0 || y < 0 || x >= screenWidth(screen) || y >= screenHeight(screen)) {
        return;
    }
    OSScreenPutPixelEx(screen, static_cast<uint32_t>(x), static_cast<uint32_t>(y), color);
}

} // namespace

bool init() {
    OSScreenInit();
    gTvSize = OSScreenGetBufferSizeEx(SCREEN_TV);
    gDrcSize = OSScreenGetBufferSizeEx(SCREEN_DRC);

    gTvBuffer = MEMAllocFromDefaultHeapEx(gTvSize, 0x100);
    gDrcBuffer = MEMAllocFromDefaultHeapEx(gDrcSize, 0x100);
    if (!gTvBuffer || !gDrcBuffer) {
        shutdown();
        return false;
    }

    OSScreenSetBufferEx(SCREEN_TV, gTvBuffer);
    OSScreenSetBufferEx(SCREEN_DRC, gDrcBuffer);
    OSScreenEnableEx(SCREEN_TV, TRUE);
    OSScreenEnableEx(SCREEN_DRC, TRUE);
    return true;
}

void shutdown() {
    if (gTvBuffer) {
        MEMFreeToDefaultHeap(gTvBuffer);
        gTvBuffer = nullptr;
    }
    if (gDrcBuffer) {
        MEMFreeToDefaultHeap(gDrcBuffer);
        gDrcBuffer = nullptr;
    }
    gTvSize = 0;
    gDrcSize = 0;
    OSScreenShutdown();
}

void beginFrame(OSScreenID screen, uint32_t clearColor) {
    OSScreenClearBufferEx(screen, clearColor);
}

void endFrame(OSScreenID screen) {
    if (screen == SCREEN_TV && gTvBuffer) {
        DCFlushRange(gTvBuffer, gTvSize);
    } else if (screen == SCREEN_DRC && gDrcBuffer) {
        DCFlushRange(gDrcBuffer, gDrcSize);
    }
    OSScreenFlipBuffersEx(screen);
}

void fillRect(OSScreenID screen, int x, int y, int w, int h, uint32_t color) {
    const int sw = screenWidth(screen);
    const int sh = screenHeight(screen);
    int x0 = std::max(0, x);
    int y0 = std::max(0, y);
    int x1 = std::min(sw, x + w);
    int y1 = std::min(sh, y + h);
    for (int py = y0; py < y1; ++py) {
        for (int px = x0; px < x1; ++px) {
            OSScreenPutPixelEx(screen, static_cast<uint32_t>(px), static_cast<uint32_t>(py), color);
        }
    }
}

void drawRectOutline(OSScreenID screen, int x, int y, int w, int h, uint32_t color, int thickness) {
    fillRect(screen, x, y, w, thickness, color);
    fillRect(screen, x, y + h - thickness, w, thickness, color);
    fillRect(screen, x, y, thickness, h, color);
    fillRect(screen, x + w - thickness, y, thickness, h, color);
}

void fillRoundedRect(OSScreenID screen, int x, int y, int w, int h, int radius, uint32_t color) {
    int r = std::max(0, std::min(radius, std::min(w, h) / 2));
    if (r == 0) {
        fillRect(screen, x, y, w, h, color);
        return;
    }
    fillRect(screen, x + r, y, w - 2 * r, h, color);
    fillRect(screen, x, y + r, r, h - 2 * r, color);
    fillRect(screen, x + w - r, y + r, r, h - 2 * r, color);

    const int rr = r * r;
    for (int dy = 0; dy < r; ++dy) {
        for (int dx = 0; dx < r; ++dx) {
            int cx = r - dx - 1;
            int cy = r - dy - 1;
            if (cx * cx + cy * cy <= rr) {
                putPixelSafe(screen, x + dx, y + dy, color);
                putPixelSafe(screen, x + w - 1 - dx, y + dy, color);
                putPixelSafe(screen, x + dx, y + h - 1 - dy, color);
                putPixelSafe(screen, x + w - 1 - dx, y + h - 1 - dy, color);
            }
        }
    }
}

void drawRoundedOutline(OSScreenID screen, int x, int y, int w, int h, int radius, uint32_t color) {
    int r = std::max(0, std::min(radius, std::min(w, h) / 2));
    fillRect(screen, x + r, y, w - 2 * r, 1, color);
    fillRect(screen, x + r, y + h - 1, w - 2 * r, 1, color);
    fillRect(screen, x, y + r, 1, h - 2 * r, color);
    fillRect(screen, x + w - 1, y + r, 1, h - 2 * r, color);

    for (int dy = 0; dy < r; ++dy) {
        for (int dx = 0; dx < r; ++dx) {
            int cx = r - dx - 1;
            int cy = r - dy - 1;
            int d2 = cx * cx + cy * cy;
            if (d2 <= r * r && d2 >= (r - 1) * (r - 1)) {
                putPixelSafe(screen, x + dx, y + dy, color);
                putPixelSafe(screen, x + w - 1 - dx, y + dy, color);
                putPixelSafe(screen, x + dx, y + h - 1 - dy, color);
                putPixelSafe(screen, x + w - 1 - dx, y + h - 1 - dy, color);
            }
        }
    }
}

std::string sanitizeForFont(const std::string& utf8) {
    std::string out;
    out.reserve(utf8.size());
    for (size_t i = 0; i < utf8.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(utf8[i]);
        if (c < 0x80) {
            out.push_back(static_cast<char>(c));
        } else if (c == 0xC3 && i + 1 < utf8.size()) {
            unsigned char n = static_cast<unsigned char>(utf8[++i]);
            switch (n) {
                case 0xA0: case 0xA1: case 0xA2: case 0xA4: out.push_back('a'); break;
                case 0xA7: out.push_back('c'); break;
                case 0xA8: case 0xA9: case 0xAA: case 0xAB: out.push_back('e'); break;
                case 0xAE: case 0xAF: out.push_back('i'); break;
                case 0xB4: case 0xB6: out.push_back('o'); break;
                case 0xB9: case 0xBB: case 0xBC: out.push_back('u'); break;
                case 0x89: case 0x88: case 0x8A: out.push_back('E'); break;
                case 0x80: case 0x82: out.push_back('A'); break;
                default: out.push_back('?'); break;
            }
        } else if (c == 0xC2 && i + 1 < utf8.size()) {
            unsigned char n = static_cast<unsigned char>(utf8[++i]);
            if (n == 0xB7) out.push_back('-');
            else if (n == 0xAB || n == 0xBB) out.push_back('"');
            else out.push_back(' ');
        } else if (c == 0xE2 && i + 2 < utf8.size()) {
            i += 2;
            out.push_back('-');
        }
    }
    return out;
}

int textWidth(const std::string& text, int scale) {
    std::string clean = sanitizeForFont(text);
    if (clean.empty()) return 0;
    return static_cast<int>(clean.size()) * 6 * scale - scale;
}

void drawText(OSScreenID screen, int x, int y, const std::string& text, uint32_t color, int scale) {
    std::string clean = sanitizeForFont(text);
    int cx = x;
    for (char ch : clean) {
        const uint8_t* cols = findGlyph(ch);
        for (int col = 0; col < 5; ++col) {
            uint8_t bits = cols[col];
            for (int row = 0; row < 7; ++row) {
                if (bits & (1U << row)) {
                    fillRect(screen, cx + col * scale, y + row * scale, scale, scale, color);
                }
            }
        }
        cx += 6 * scale;
    }
}

void drawTextCentered(OSScreenID screen, int x, int y, int w, int h,
                      const std::string& text, uint32_t color, int scale) {
    int tw = textWidth(text, scale);
    int th = 7 * scale;
    int tx = x + (w - tw) / 2;
    int ty = y + (h - th) / 2;
    drawText(screen, tx, ty, text, color, scale);
}

} // namespace pr_gfx
