#pragma once

#include <Arduino.h>

#include "bruce_zero_assets.h"
#include "bruce_zero_font.h"

// BRUCE ZERO interface for the ESP32-Classic 128x64 SSD1306.
//
// This layer only draws screens. Menu entries, their callbacks and the button
// driver remain Bruce's own. The draw functions are templates so that they can
// also be rendered on a PC for testing.
//
// Bicolour panels are yellow on rows 0..15 and blue below, so headers and the
// top menu row stay inside rows 0..15.

// The maker name shown on the boot and About screens. Change it here.
constexpr const char *BZ_BRAND = "FoxCipher";

constexpr uint16_t BZ_ON = 0xFFFF;
constexpr uint16_t BZ_OFF = 0x0000;
constexpr int BZ_LIST_ROWS = 4;

struct BzStatus {
    uint8_t wifi = 0; // 0 off, 1 on, 2 connected
    bool ble = false;
    bool sd = false;
    char time[8] = ""; // "12:34", empty until the clock is set
};

// Text area of the highlighted list row, used to scroll long labels.
struct BzRow {
    int x = 0;
    int y = 0;
    int width = 0;
};

// Runtime screens, implemented in bruce_zero_ui.cpp.
void bzBootSplash();
bool bzHomeScreen();  // false: another task took over the screen
bool bzAboutScreen(); // false: user held OK to go back

// ---------------------------------------------------------------- text

inline BzGlyph bzGlyph(char c, bool bold) {
    const unsigned char u = static_cast<unsigned char>(c);
    // control characters and UTF-8 continuation bytes take no space
    if (u < 32 || (u >= 0x80 && u < 0xC0)) return BzGlyph{0, {0}};
    const char shown = u > 126 ? '?' : c;
    BzGlyph g = kBzFont[shown - 32];
    if (!bold || shown == ' ') return g;
    for (const BzBoldGlyph &b : kBzBold)
        if (b.c == shown) return b.glyph;
    for (uint8_t &row : g.rows) row |= row << 1;
    g.width += 1;
    return g;
}

inline int bzTextWidth(const char *s, bool bold = false) {
    int width = 0;
    for (; *s; ++s) {
        const int w = bzGlyph(*s, bold).width;
        if (w) width += w + 1;
    }
    return width ? width - 1 : 0;
}

// Longest start of `s` that fits, with ".." when something was cut.
inline String bzFit(const char *s, int width, bool bold = false, bool dots = true) {
    if (bzTextWidth(s, bold) <= width) return String(s);
    const int room = dots ? width - bzTextWidth("..", bold) - 1 : width;
    int used = 0, length = 0;
    while (s[length]) {
        const int w = bzGlyph(s[length], bold).width;
        if (w && used + w > room) break;
        if (w) used += w + 1;
        ++length;
    }
    String cut = String(s).substring(0, length);
    if (dots) cut += "..";
    return cut;
}

template <typename Display>
inline void bzText(Display &d, int x, int y, const char *s, bool inverted = false, bool bold = false) {
    d.setTextColor(inverted ? BZ_OFF : BZ_ON, inverted ? BZ_ON : BZ_OFF);
    d.log_text(String(s), x, y); // keeps the WebUI screen mirror working
    for (; *s; ++s) {
        const BzGlyph g = bzGlyph(*s, bold);
        if (!g.width) continue;
        for (int row = 0; row < 9; ++row)
            for (int col = 0; col < g.width; ++col)
                if (g.rows[row] >> col & 1) d.drawPixel(x + col, y + row, inverted ? BZ_OFF : BZ_ON);
        x += g.width + 1;
    }
    d.setTextColor(BZ_ON, BZ_OFF); // tool screens expect the normal colours
}

template <typename Display>
inline void bzCentre(Display &d, int cx, int y, const char *s, bool bold = false, bool inverted = false) {
    bzText(d, cx - bzTextWidth(s, bold) / 2, y, s, inverted, bold);
}

// ---------------------------------------------------------------- screens

template <typename Display> inline void bzBegin(Display &d) {
    d.startWrite(); // draw into the buffer; endWrite() sends one frame
    d.fillScreen(BZ_OFF);
    d.setTextSize(1);
    d.setTextDatum(0);
}

// glitch != 0 shears the picture into offset slices.
template <typename Display>
inline void bzDrawFox(Display &d, int x, int y, const uint8_t *face, int glitch = 0) {
    static const int8_t shift[] = {-3, 2, 0, -1, 3, -2, 1, 0};
    constexpr int kSlice = 6;
    constexpr int kStride = (BZ_FOX_W + 7) / 8;
    for (int row = 0, i = 0; row < BZ_FOX_H; row += kSlice, ++i) {
        const int height = BZ_FOX_H - row < kSlice ? BZ_FOX_H - row : kSlice;
        d.drawXBitmap(x + shift[i] * glitch, y + row, face + row * kStride, BZ_FOX_W, height, BZ_ON);
    }
}

// progress < 0: the reveal (face in the dark); otherwise the full splash.
template <typename Display>
inline void bzDrawBoot(Display &d, const uint8_t *face, int glitch, int progress) {
    bzBegin(d);
    if (face) bzDrawFox(d, progress < 0 ? 34 : 1, 17, face, glitch);
    if (progress >= 0) {
        d.drawXBitmap(13, 1, kBzLogo, 101, 13, BZ_ON);
        bzCentre(d, 95, 24, "by");
        bzCentre(d, 95, 36, BZ_BRAND, true);
        d.drawRoundRect(67, 52, 56, 7, 3, BZ_ON);
        if (progress > 0) d.fillRect(69, 54, 52 * progress / 100, 3, BZ_ON);
    } else if (glitch) { // the logo tears in with the face
        constexpr int kStride = (101 + 7) / 8;
        d.drawXBitmap(13 + 3 * glitch, 1, kBzLogo, 101, 6, BZ_ON);
        d.drawXBitmap(13 - 3 * glitch, 7, kBzLogo + 6 * kStride, 101, 7, BZ_ON);
    }
    d.endWrite();
}

// pose: 0 watching, 1 snarl, 2 narrowed eyes, 3 glitch
template <typename Display>
inline void bzDrawHome(Display &d, const BzStatus &s, int pose, bool cursor) {
    bzBegin(d);
    bzText(d, 2, 4, "BRUCE ZERO", false, true);

    // Status icons appear only while something is active.
    int x = 126;
    if (s.time[0]) {
        x -= bzTextWidth(s.time);
        bzText(d, x, 4, s.time);
        x -= 5;
    }
    if (s.sd) d.drawXBitmap(x -= 9, 3, kBzSmallSd, 8, 8, BZ_ON);
    if (s.ble) d.drawXBitmap(x -= 10, 3, kBzSmallBle, 8, 8, BZ_ON);
    if (s.wifi) d.drawXBitmap(x -= 10, 3, kBzSmallWifi, 8, 8, BZ_ON);

    const uint8_t *face = pose == 1 ? kBzFoxSnarl : pose == 2 ? kBzFoxSquint : kBzFoxIdle;
    bzDrawFox(d, 1, 17, face, pose == 3 ? 1 : 0);

    String line("> ");
    line += s.wifi == 2 ? "online" : s.ble ? "BLE on" : "watching";
    if (cursor) line += "_";
    bzText(d, 67, 34, line.c_str());
    d.endWrite();
}

template <typename Display> inline void bzScrollbar(Display &d, int top, int height, int index, int count) {
    for (int y = top; y < top + height; y += 3) d.drawPixel(126, y, BZ_ON);
    int thumb = height / count;
    if (thumb < 7) thumb = 7;
    d.fillRect(125, top + (height - thumb) * index / (count - 1), 3, thumb, BZ_ON);
}

// Flipper-style main menu: previous, selected (framed) and next entry.
// Options needs size() and [i].label (an Arduino String).
template <typename Display, typename Options>
inline void bzDrawMainMenu(Display &d, const Options &options, int index) {
    const int count = static_cast<int>(options.size());
    bzBegin(d);

    auto entry = [&](int i, int iconY, int textY, bool bold) {
        const char *name = options[i].label.c_str();
        const uint8_t *icon = kBzIconGeneric;
        struct Known {
            const char *name;
            const uint8_t *icon;
        };
        static const Known known[] = {
            {"WiFi",   kBzIconWifi  },
            {"BLE",    kBzIconBle   },
            {"RF",     kBzIconRf    },
            {"NRF24",  kBzIconNrf   },
            {"IR",     kBzIconIr    },
            {"GPS",    kBzIconGps   },
            {"RFID",   kBzIconRfid  },
            {"Files",  kBzIconFiles },
            {"Clock",  kBzIconClock },
            {"Others", kBzIconOthers},
            {"Config", kBzIconConfig},
        };
        for (const Known &k : known)
            if (strcmp(k.name, name) == 0) icon = k.icon;
        d.drawXBitmap(8, iconY, icon, 12, 12, BZ_ON);
        bzText(d, 28, textY, bzFit(name, 90, bold).c_str(), false, bold);
    };

    if (count > 2) entry((index + count - 1) % count, 2, 4, false);
    d.drawRoundRect(0, 19, 122, 26, 4, BZ_ON);
    d.drawFastHLine(3, 45, 117, BZ_ON); // soft shadow under the frame
    d.drawFastVLine(122, 23, 19, BZ_ON);
    entry(index, 26, 28, true);
    if (count > 1) entry((index + 1) % count, 50, 52, false);
    if (count > 1) bzScrollbar(d, 0, 64, index, count);
    d.endWrite();
}

// Titled list used by submenus and the file browser.
template <typename Display, typename LabelFn, typename IconFn>
inline BzRow bzDrawList(Display &d, const char *title, int count, int index, bool icons, LabelFn label, IconFn icon) {
    const int first = index >= BZ_LIST_ROWS ? index - BZ_LIST_ROWS + 1 : 0;
    BzRow selected;
    bzBegin(d);
    bzText(d, 4, 3, bzFit(title, 118, true).c_str(), false, true);
    d.drawFastHLine(0, 14, 128, BZ_ON);

    const int textX = icons ? 16 : 6;
    const int width = 119 - textX;
    for (int row = 0; row < BZ_LIST_ROWS && first + row < count; ++row) {
        const int i = first + row;
        const int y = 16 + row * 12;
        const bool current = i == index;
        if (current) {
            d.fillRoundRect(0, y, 122, 12, 3, BZ_ON);
            selected.x = textX;
            selected.y = y + 2;
            selected.width = width;
        }
        const uint8_t *bitmap = icon(i);
        if (bitmap) d.drawXBitmap(5, y + 2, bitmap, 8, 8, current ? BZ_OFF : BZ_ON);
        const String text = label(i);
        bzText(d, textX, y + 2, bzFit(text.c_str(), width).c_str(), current);
    }
    if (count > BZ_LIST_ROWS) bzScrollbar(d, 16, 48, index, count);
    d.endWrite();
    return selected;
}

// Call repeatedly: slides a long highlighted label one character at a time.
template <typename Display>
inline void bzScrollRow(Display &d, const String &text, int x, int y, int width) {
    static String last;
    static unsigned start = 0;
    static unsigned long next = 0;
    if (width <= 0 || bzTextWidth(text.c_str()) <= width) return;
    const unsigned long now = millis();
    if (text != last) {
        last = text;
        start = 0;
        next = now + 900;
        return;
    }
    if (now < next) return;
    const bool atEnd = bzTextWidth(text.c_str() + start) <= width;
    start = atEnd ? 0 : start + 1;
    const bool pause = start == 0 || bzTextWidth(text.c_str() + start) <= width;
    next = now + (pause ? 900 : 220);
    d.startWrite();
    d.fillRect(x, y, width, 9, BZ_ON);
    bzText(d, x, y, bzFit(text.c_str() + start, width, false, false).c_str(), true);
    d.endWrite();
}

// Word-wraps into `lines`, honouring '\n'. Returns the number of lines used.
inline int bzWrap(const String &text, int width, String *lines, int maxLines) {
    const char *p = text.c_str();
    int used = 0;
    while (*p && used < maxLines) {
        while (*p == ' ') ++p;
        int length = 0, lastSpace = -1, w = 0;
        while (p[length] && p[length] != '\n') {
            const int glyph = bzGlyph(p[length], false).width;
            if (glyph && w + glyph > width) break;
            if (glyph) w += glyph + 1;
            if (p[length] == ' ') lastSpace = length;
            ++length;
        }
        int take = length, skip = length;
        if (p[length] == '\n') skip = length + 1;
        else if (p[length] && lastSpace > 0) {
            take = lastSpace;
            skip = lastSpace + 1;
        }
        lines[used++] = String(p).substring(0, take);
        p += skip;
    }
    return used;
}

// Info, warning and error messages.
template <typename Display> inline void bzDrawDialog(Display &d, const String &text) {
    String lines[4];
    const int count = bzWrap(text, 120, lines, 4);
    bzBegin(d);
    bzCentre(d, 64, 4, "BRUCE ZERO", true);
    d.drawRoundRect(0, 16, 128, 48, 5, BZ_ON);
    const bool bold = count == 1 && bzTextWidth(lines[0].c_str(), true) <= 120;
    int y = 16 + (48 - (count * 11 - 2)) / 2;
    for (int i = 0; i < count; ++i, y += 11) bzCentre(d, 64, y, lines[i].c_str(), bold);
    d.endWrite();
}

// Question with up to three on-screen choices.
template <typename Display>
inline void bzDrawMessage(Display &d, const String &text, const char *const *choices, int count, int selected) {
    String lines[3];
    const int used = bzWrap(text, 122, lines, 3);
    bzBegin(d);
    bzCentre(d, 64, 4, "BRUCE ZERO", true);
    for (int i = 0; i < used; ++i) bzCentre(d, 64, 18 + i * 11, lines[i].c_str());
    const int slot = 128 / count;
    for (int i = 0; i < count; ++i) {
        const bool current = i == selected;
        const int x = i * slot + 1;
        if (current) d.fillRoundRect(x, 50, slot - 2, 14, 4, BZ_ON);
        else d.drawRoundRect(x, 50, slot - 2, 14, 4, BZ_ON);
        bzCentre(d, x + (slot - 2) / 2, 53, bzFit(choices[i], slot - 6).c_str(), false, current);
    }
    d.endWrite();
}

template <typename Display> inline void bzDrawProgress(Display &d, const String &message, int percent) {
    bzBegin(d);
    bzCentre(d, 64, 4, "BRUCE ZERO", true);
    bzCentre(d, 64, 22, bzFit(message.c_str(), 124).c_str());
    d.drawRoundRect(8, 35, 112, 11, 4, BZ_ON);
    if (percent > 0) d.fillRect(11, 38, 106 * percent / 100, 5, BZ_ON);
    char value[8];
    snprintf(value, sizeof(value), "%d%%", percent);
    bzCentre(d, 64, 51, value);
    d.endWrite();
}

// Header used by tool screens.
template <typename Display> inline void bzDrawTitle(Display &d, const String &title) {
    d.startWrite();
    d.fillRect(0, 0, 128, 16, BZ_OFF);
    bzCentre(d, 64, 3, bzFit(title.c_str(), 124, true).c_str(), true);
    d.drawFastHLine(0, 15, 128, BZ_ON);
    d.endWrite();
}

template <typename Display> inline void bzDrawAbout(Display &d) {
    bzBegin(d);
    d.drawXBitmap(13, 1, kBzLogo, 101, 13, BZ_ON);
    bzDrawFox(d, 0, 17, kBzFoxIdle);
    bzCentre(d, 94, 19, "JANE BOX");
    bzCentre(d, 94, 29, "CYBER FOX");
    bzCentre(d, 94, 41, BZ_BRAND, true);
    bzCentre(d, 94, 53, "based on Bruce"); // required credit
    d.endWrite();
}
