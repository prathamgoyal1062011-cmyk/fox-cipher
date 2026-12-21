BRUCE ZERO by FoxCipher
Interface for Bruce Lite on ESP32 DevKit V1 + SSD1306 128x64.
Based on BRUCE (AGPL-3.0, see LICENSE).

SCREENS
- Boot: eyes open in the dark, glitch reveal, loading bar. Any button skips it.
- Home: fierce fox that narrows its eyes, snarls and glitches, with a
  terminal-style status line. WiFi / BLE / SD icons appear only when active;
  time appears once the clock is set.
- Main menu: previous / selected / next, with 12x12 icons.
- Submenus and file list: titled list with rounded highlight.
- Messages, questions, progress and tool titles use the same style.
- About (Config > About), then Bruce's usual device information.
No button hints are shown on these screens.

STILL IN THE OLD 6x8 FONT
Text printed by the individual tools, and the on-screen keyboard. Their
layouts depend on fixed character widths.

BUTTONS (to GND, unchanged)
  GPIO32  down
  GPIO33  up
  GPIO25  press = OK, hold 0.7 s = back (in the main menu: home screen)

OLED: SDA GPIO21, SCL GPIO22, address 0x3C (0x3D fallback), unchanged.

CHANGE THE MAKER NAME
  boards/ESP32-Classic/bruce_zero_ui.h -> BZ_BRAND (about 14 letters max)

FILES
  New:     boards/ESP32-Classic/bruce_zero_ui.cpp
           boards/ESP32-Classic/bruce_zero_assets.h  (fox, logo, icons)
           boards/ESP32-Classic/bruce_zero_font.h
           .github/workflows/build_bruce_zero.yml
  Changed: boards/ESP32-Classic/bruce_zero_ui.h
           include/tftLogger.h   (lets the WebUI mirror see the new font)
           src/main.cpp
           src/core/display.cpp
           src/core/settings.cpp (clock screen hint)
           src/core/menu_items/ConfigMenu.cpp

No menu entry or tool was removed or renamed.

TEST STATUS
- Tested on a PC with stand-in Arduino libraries: screen drawing and button
  flow.
- NOT compiled for ESP32 yet, and NOT tried on real hardware.

BUILD
  Cloud: GitHub > Actions > "Build BRUCE ZERO"
  Local: pio run -e esp32doit-devkit-v1-headless
  Output: BRUCER-LITE-ESP32DOIT.bin (flash at address 0x0)

KNOWN, FROM THE ORIGINAL FIRMWARE
- After about a minute idle, the first button press only "wakes" the device,
  even though this OLED stays lit.
