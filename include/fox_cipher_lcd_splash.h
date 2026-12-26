
#pragma once

#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <esp_system.h>

class FoxCipherLCD {
private:
    LiquidCrystal_I2C lcd;
    unsigned long lastUpdate = 0;
    unsigned long startTime = 0;
    uint8_t screen = 0;

public:
    FoxCipherLCD(uint8_t address = 0x27)
        : lcd(address, 16, 2) {}

    void begin() {
        Wire.begin(21, 22);
        lcd.init();
        lcd.backlight();

        startTime = millis();

        lcd.clear();
        lcd.setCursor(2, 0);
        lcd.print("FOX CIPHER");
        lcd.setCursor(2, 1);
        lcd.print("Made by Pratham");

        delay(1800);

        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("PHANTOM FOX");
        lcd.setCursor(0, 1);
        lcd.print("Initializing...");
        delay(1000);

        lcd.clear();
    }

    void update() {
        if (millis() - lastUpdate < 2500) return;
        lastUpdate = millis();

        lcd.clear();

        switch (screen) {
            case 0:
                lcd.setCursor(0, 0);
                lcd.print("SYSTEM: ONLINE");
                lcd.setCursor(0, 1);
                lcd.print("ESP32: READY");
                break;

            case 1:
                lcd.setCursor(0, 0);
                lcd.print("FREE HEAP:");
                lcd.setCursor(0, 1);
                lcd.print(ESP.getFreeHeap() / 1024);
                lcd.print(" KB");
                break;

            case 2: {
                unsigned long seconds =
                    (millis() - startTime) / 1000;

                lcd.setCursor(0, 0);
                lcd.print("UPTIME:");
                lcd.setCursor(0, 1);

                lcd.print(seconds / 3600);
                lcd.print("h ");
                lcd.print((seconds / 60) % 60);
                lcd.print("m ");
                lcd.print(seconds % 60);
                lcd.print("s");
                break;
            }

            case 3:
                lcd.setCursor(0, 0);
                lcd.print("CPU FREQUENCY");
                lcd.setCursor(0, 1);
                lcd.print(ESP.getCpuFreqMHz());
                lcd.print(" MHz");
                break;

            case 4:
                lcd.setCursor(0, 0);
                lcd.print("FLASH MEMORY");
                lcd.setCursor(0, 1);
                lcd.print(ESP.getFlashChipSize() / 1048576);
                lcd.print(" MB");
                break;
        }

        screen = (screen + 1) % 5;
    }
};
