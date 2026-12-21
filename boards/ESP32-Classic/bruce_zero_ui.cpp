// Runtime side of the BRUCE ZERO screens. See bruce_zero_ui.h.
#include <WiFi.h>
#include <globals.h>

#include "bruce_zero_ui.h"
#include "core/display.h"
#include "core/utils.h"

namespace {

constexpr unsigned long kStatusPollMs = 500;

// Consume every latched navigation event. Returns true if a button other than
// Back was pressed; `back` reports a long-press on OK. check() is evaluated for
// every flag so that nothing stays latched and leaks into the next screen.
bool takeButtons(bool &back) {
    back = check(EscPress);
    bool pressed = check(SelPress);
    pressed |= check(DownPress);
    pressed |= check(NextPress);
    pressed |= check(PrevPress);
    pressed |= check(UpPress);
    return pressed;
}

// Waits, returning true early if any button is pressed.
bool waitOrSkip(unsigned long ms) {
    const unsigned long started = millis();
    bool back = false;
    while (millis() - started < ms) {
        if (takeButtons(back) || back) return true;
        delay(10);
    }
    return false;
}

BzStatus readStatus() {
    BzStatus s;
    if (WiFi.getMode() != WIFI_MODE_NULL) s.wifi = wifiConnected ? 2 : 1;
    s.ble = BLEConnected;
    s.sd = sdcardMounted;
    if (clock_set) {
        updateTimeStr(rtc.getTimeStruct());
        snprintf(s.time, sizeof(s.time), "%.5s", timeStr); // HH:MM
    }
    return s;
}

bool sameStatus(const BzStatus &a, const BzStatus &b) {
    return a.wifi == b.wifi && a.ble == b.ble && a.sd == b.sd && strcmp(a.time, b.time) == 0;
}

} // namespace

void bzBootSplash() {
    struct Frame {
        const uint8_t *face;
        int glitch;
        unsigned long ms;
    };
    // Eyes open in the dark, flicker, then the face tears into view.
    const Frame reveal[] = {
        {kBzFoxEyes,  0,  380},
        {nullptr,     0,  90 },
        {kBzFoxEyes,  0,  200},
        {kBzFoxSnarl, 2,  70 },
        {kBzFoxEyes,  -1, 60 },
        {kBzFoxSnarl, -2, 70 },
        {kBzFoxIdle,  1,  60 },
        {kBzFoxIdle,  0,  160},
    };
    for (const Frame &f : reveal) {
        bzDrawBoot(tft, f.face, f.glitch, -1);
        if (waitOrSkip(f.ms)) return;
    }
    for (int progress = 0; progress <= 100; progress += 25) {
        const bool done = progress == 100;
        bzDrawBoot(tft, done ? kBzFoxSnarl : kBzFoxIdle, 0, progress);
        if (waitOrSkip(done ? 600 : 130)) return;
    }
}

bool bzHomeScreen() {
    struct Step {
        int pose;
        unsigned long ms;
    };
    static const Step idle[] = {{0, 2600}, {2, 160}, {0, 1800}, {1, 550}, {0, 2400}, {3, 90}, {0, 60}, {3, 90}};
    constexpr int kSteps = sizeof(idle) / sizeof(idle[0]);

    // Marker: if a serial or WebUI command opens another menu, this changes.
    menuOptionLabel = "Home";
    menuOptionType = MENU_TYPE_MAIN;

    BzStatus shown = readStatus();
    unsigned long polledAt = millis();
    unsigned long steppedAt = millis();
    int step = 0;
    bool cursor = true;
    bool dirty = true;
    bool back = false;

    while (true) {
        if (menuOptionLabel != "Home") return false;
        if (forceMenuOption >= 0) return true; // remote menu selection
        if (takeButtons(back)) return true;    // holding OK here does nothing

        const unsigned long now = millis();
        if (now - polledAt >= kStatusPollMs) {
            polledAt = now;
            const BzStatus latest = readStatus();
            if (!sameStatus(latest, shown)) {
                shown = latest;
                dirty = true;
            }
        }
        if (now - steppedAt >= idle[step].ms) {
            steppedAt = now;
            step = (step + 1) % kSteps;
            dirty = true;
        }
        if (cursor != ((now / 500) % 2 == 0)) {
            cursor = !cursor;
            dirty = true;
        }
        if (dirty) {
            bzDrawHome(tft, shown, idle[step].pose, cursor);
            dirty = false;
        }
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

bool bzAboutScreen() {
    bzDrawAbout(tft);
    bool back = false;
    while (true) {
        const bool pressed = takeButtons(back);
        if (back) return false;
        if (pressed) return true;
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
