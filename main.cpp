#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <LiquidCrystal_I2C.h>

// BRUCE ZERO V2 — FOX CIPHER UI shell
// Safe standalone interface demo. This is NOT a replacement for BRUCE firmware.

static constexpr int PIN_SDA = 21;
static constexpr int PIN_SCL = 22;
static constexpr int BTN_DOWN = 32;
static constexpr int BTN_UP = 33;
static constexpr int BTN_SELECT = 25;
static constexpr int BTN_BACK = 26; // Verify GPIO26 is unused before wiring.
static constexpr uint8_t OLED_ADDR = 0x3C;
static constexpr uint8_t LCD_ADDR = 0x27; // Change to 0x3F if your backpack uses that address.

Adafruit_SSD1306 oled(128, 64, &Wire, -1);
LiquidCrystal_I2C lcd(LCD_ADDR, 16, 2);

enum class Screen : uint8_t { HOME, MENU, DASHBOARD, DISPLAY_INFO, INPUT_TEST, ABOUT };
Screen screen = Screen::HOME;

const char *menuItems[] = {"Dashboard", "Display info", "Input test", "About FOX"};
constexpr uint8_t MENU_COUNT = sizeof(menuItems) / sizeof(menuItems[0]);
uint8_t menuIndex = 0;

struct Button {
  uint8_t pin;
  bool stable = HIGH;
  bool lastRead = HIGH;
  uint32_t changedAt = 0;
  bool pressedEvent = false;
};
Button buttons[] = {{BTN_DOWN}, {BTN_UP}, {BTN_SELECT}, {BTN_BACK}};
constexpr uint16_t DEBOUNCE_MS = 28;

uint32_t bootAt = 0;
uint32_t lastFrame = 0;
uint32_t lastLcd = 0;
uint8_t foxFrame = 0;

void updateButton(Button &b, uint32_t now) {
  b.pressedEvent = false;
  bool reading = digitalRead(b.pin);
  if (reading != b.lastRead) {
    b.lastRead = reading;
    b.changedAt = now;
  }
  if ((now - b.changedAt) >= DEBOUNCE_MS && reading != b.stable) {
    b.stable = reading;
    if (b.stable == LOW) b.pressedEvent = true;
  }
}
bool takePress(uint8_t index) {
  bool v = buttons[index].pressedEvent;
  buttons[index].pressedEvent = false;
  return v;
}

void drawFox(int x, int y, uint8_t frame) {
  // Original simple geometric fox mark, drawn in monochrome.
  oled.drawTriangle(x + 4, y + 17, x + 13, y + 0, x + 22, y + 17, SSD1306_WHITE);
  oled.drawTriangle(x + 22, y + 17, x + 31, y + 0, x + 40, y + 17, SSD1306_WHITE);
  oled.fillTriangle(x + 9, y + 15, x + 13, y + 5, x + 18, y + 15, SSD1306_BLACK);
  oled.fillTriangle(x + 26, y + 15, x + 31, y + 5, x + 35, y + 15, SSD1306_BLACK);
  oled.drawRoundRect(x + 7, y + 13, 31, 24, 7, SSD1306_WHITE);
  oled.drawPixel(x + 16, y + 24, SSD1306_WHITE);
  oled.drawPixel(x + 29, y + 24, SSD1306_WHITE);
  oled.drawLine(x + 20, y + 29, x + 24, y + 29, SSD1306_WHITE);
  oled.drawLine(x + 22, y + 29, x + 22, y + 32, SSD1306_WHITE);
  int tailY = (frame & 1) ? 2 : 5;
  oled.drawLine(x + 39, y + 31, x + 47, y + 25 + tailY, SSD1306_WHITE);
  oled.drawLine(x + 47, y + 25 + tailY, x + 51, y + 20 + tailY, SSD1306_WHITE);
}

void header(const char *name) {
  oled.fillRect(0, 0, 128, 12, SSD1306_WHITE);
  oled.setTextColor(SSD1306_BLACK);
  oled.setTextSize(1);
  oled.setCursor(4, 2);
  oled.print(name);
  oled.setTextColor(SSD1306_WHITE);
  oled.drawFastHLine(0, 13, 128, SSD1306_WHITE);
}

void drawHome(uint32_t now) {
  oled.clearDisplay();
  drawFox(37, 8, foxFrame);
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1);
  oled.setCursor(0, 49);
  oled.print("FOX CIPHER");
  oled.setCursor(78, 49);
  oled.print("V2 UI");
  oled.setCursor(0, 58);
  oled.print("SELECT: MENU");
  oled.display();
}

void drawMenu() {
  oled.clearDisplay();
  header("FOX CIPHER  /  MENU");
  for (uint8_t i = 0; i < MENU_COUNT; ++i) {
    int y = 17 + i * 11;
    if (i == menuIndex) {
      oled.fillRoundRect(2, y - 1, 124, 10, 3, SSD1306_WHITE);
      oled.setTextColor(SSD1306_BLACK);
    } else {
      oled.setTextColor(SSD1306_WHITE);
    }
    oled.setCursor(8, y);
    oled.print(i == menuIndex ? "> " : "  ");
    oled.print(menuItems[i]);
  }
  oled.display();
}

void drawDashboard(uint32_t now) {
  oled.clearDisplay();
  header("SYSTEM  /  DASHBOARD");
  oled.setTextColor(SSD1306_WHITE);
  oled.setCursor(4, 19); oled.print("STATE"); oled.setCursor(64, 19); oled.print("READY");
  oled.setCursor(4, 32); oled.print("UPTIME"); oled.setCursor(64, 32); oled.print((now - bootAt) / 1000); oled.print(" s");
  oled.setCursor(4, 45); oled.print("FREE RAM"); oled.setCursor(64, 45); oled.print(ESP.getFreeHeap() / 1024); oled.print(" KB");
  oled.setCursor(4, 57); oled.print("BACK = MENU");
  oled.display();
}

void drawDisplayInfo() {
  oled.clearDisplay();
  header("DISPLAY  /  INFO");
  oled.setTextColor(SSD1306_WHITE);
  oled.setCursor(4, 20); oled.print("OLED  128 x 64");
  oled.setCursor(4, 33); oled.print("I2C   0x3C");
  oled.setCursor(4, 46); oled.print("LCD   16 x 2 / 0x27");
  oled.setCursor(4, 57); oled.print("BACK = MENU");
  oled.display();
}

void drawInputTest() {
  oled.clearDisplay();
  header("INPUT  /  TEST");
  const char *names[] = {"DOWN", "UP", "SELECT", "BACK"};
  for (int i = 0; i < 4; ++i) {
    oled.setCursor(5, 18 + i * 11);
    oled.print(names[i]);
    oled.setCursor(88, 18 + i * 11);
    oled.print(buttons[i].stable == LOW ? "DOWN" : "UP");
  }
  oled.display();
}

void drawAbout() {
  oled.clearDisplay();
  header("ABOUT  /  FOX CIPHER");
  oled.setTextColor(SSD1306_WHITE);
  oled.setCursor(4, 21); oled.print("BRUCE ZERO V2");
  oled.setCursor(4, 34); oled.print("UI SHELL BUILD");
  oled.setCursor(4, 47); oled.print("ESP32 DOIT / 4MB");
  oled.setCursor(4, 58); oled.print("BACK = MENU");
  oled.display();
}

void updateLcd(uint32_t now) {
  if (now - lastLcd < 500) return;
  lastLcd = now;
  lcd.setCursor(0, 0);
  lcd.print("FOX CIPHER      ");
  lcd.setCursor(0, 1);
  switch (screen) {
    case Screen::HOME: lcd.print("Ready  SELECT>  "); break;
    case Screen::MENU: lcd.print("Menu            "); break;
    case Screen::DASHBOARD: lcd.print("System: READY   "); break;
    case Screen::DISPLAY_INFO: lcd.print("Displays: OK    "); break;
    case Screen::INPUT_TEST: lcd.print("Inputs: LIVE    "); break;
    case Screen::ABOUT: lcd.print("V2 UI shell     "); break;
  }
}

void render(uint32_t now) {
  switch (screen) {
    case Screen::HOME: drawHome(now); break;
    case Screen::MENU: drawMenu(); break;
    case Screen::DASHBOARD: drawDashboard(now); break;
    case Screen::DISPLAY_INFO: drawDisplayInfo(); break;
    case Screen::INPUT_TEST: drawInputTest(); break;
    case Screen::ABOUT: drawAbout(); break;
  }
  updateLcd(now);
}

void navigate(uint32_t now) {
  if (takePress(0)) { // Down
    if (screen == Screen::MENU) menuIndex = (menuIndex + 1) % MENU_COUNT;
  }
  if (takePress(1)) { // Up
    if (screen == Screen::MENU) menuIndex = (menuIndex + MENU_COUNT - 1) % MENU_COUNT;
  }
  if (takePress(2)) { // Select
    if (screen == Screen::HOME) screen = Screen::MENU;
    else if (screen == Screen::MENU) {
      switch (menuIndex) {
        case 0: screen = Screen::DASHBOARD; break;
        case 1: screen = Screen::DISPLAY_INFO; break;
        case 2: screen = Screen::INPUT_TEST; break;
        default: screen = Screen::ABOUT; break;
      }
    }
  }
  if (takePress(3)) { // Dedicated Back
    if (screen == Screen::MENU) screen = Screen::HOME;
    else if (screen != Screen::HOME) screen = Screen::MENU;
  }
  (void)now;
}

void setup() {
  Serial.begin(115200);
  bootAt = millis();
  for (auto &b : buttons) pinMode(b.pin, INPUT_PULLUP);

  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(100000);

  if (!oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("OLED init failed");
    while (true) delay(100);
  }
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1);
  oled.setCursor(8, 26);
  oled.print("FOX CIPHER");
  oled.setCursor(8, 40);
  oled.print("INITIALIZING...");
  oled.display();

  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("FOX CIPHER");
  lcd.setCursor(0, 1); lcd.print("Starting V2 UI");
  delay(650);
  render(millis());
}

void loop() {
  uint32_t now = millis();
  for (auto &b : buttons) updateButton(b, now);
  navigate(now);

  if (now - lastFrame >= 90) {
    lastFrame = now;
    ++foxFrame;
    render(now);
  }
  delay(2);
}
