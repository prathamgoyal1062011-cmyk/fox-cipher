# BRUCE ZERO V2 — FOX CIPHER UI shell

This is a **standalone UI prototype**, not a replacement for your existing BRUCE firmware.
It demonstrates the dual-display layout, fox identity, four-button navigation, menu states,
debounced inputs, and basic local diagnostics. It does not include wireless attack, disruption,
spoofing, or unauthorized-access functions, and it does not preserve BRUCE's existing feature set.

## Target
- ESP32 DOIT DevKit V1, classic ESP32, 4 MB flash
- SSD1306 OLED 128x64 at I2C 0x3C
- 16x2 I2C LCD at 0x27 (change to 0x3F if needed)
- SDA GPIO21, SCL GPIO22
- Down GPIO32, Up GPIO33, Select GPIO25, Back GPIO26

## Wiring notes
- Buttons: each button between its GPIO and GND; firmware uses INPUT_PULLUP.
- Both displays share SDA/SCL and must have different I2C addresses.
- **Important:** ESP32 GPIOs are NOT 5V tolerant. Many 5V LCD backpacks pull SDA/SCL up to 5V.
  Use a bidirectional I2C level shifter, or ensure the bus pull-ups are safely pulled to 3.3V.
  Do not connect 5V I2C pull-ups directly to ESP32 pins.
- GPIO26 is provisional. Check that no other attached hardware or existing board function uses it
  before connecting the Back button.

## Build
1. Open this folder in VS Code with PlatformIO installed.
2. Select environment `esp32doit-devkit-v1`.
3. Build first; do not flash over your working V1 until you have verified wiring and behavior.
4. LCD address is configured by `LCD_ADDR` in `src/main.cpp`.

## Current UI states
HOME, MENU, DASHBOARD, DISPLAY_INFO, INPUT_TEST, ABOUT.
LCD mirrors the current state in short status text.

## Important limitation
This project is a clean UI shell. Integrating it into BRUCER-LITE requires its editable source tree
and a careful pin/peripheral audit. A compiled `.bin` cannot be safely edited into a V2.
