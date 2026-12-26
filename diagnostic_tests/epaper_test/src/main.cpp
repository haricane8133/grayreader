#include <Arduino.h>
#include <SPI.h>
#include <GxEPD2_BW.h>
#include <Fonts/FreeMonoBold9pt7b.h>
#include <Fonts/FreeMonoBold12pt7b.h>
#include <Fonts/FreeMonoBold18pt7b.h>

// Shared SPI bus (XIAO ESP32-S3 Plus)
static constexpr int SPI_SCK  = 7;   // D8  (shared with SD SCK)
static constexpr int SPI_MISO = 8;   // D9  (SD only)
static constexpr int SPI_MOSI = 9;   // D10 (shared with SD MOSI)

// ePaper (DESPI-C02) control pins
static constexpr int EPD_CS   = 38;  // D11
static constexpr int EPD_DC   = 39;  // D12
static constexpr int EPD_RST  = 40;  // D13
static constexpr int EPD_BUSY = 44;  // D7 (GPIO41/D14 pad damaged)

// SD card CS (must stay HIGH while testing ePaper)
static constexpr int SD_CS    = 42;  // D15

GxEPD2_BW<GxEPD2_576_GDEH0576T81, GxEPD2_576_GDEH0576T81::HEIGHT> display(
    GxEPD2_576_GDEH0576T81(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));

static void printBusyState(const char* label) {
  Serial.printf("[EPD] %s: BUSY (GPIO%d) = %s (%d)\n",
                label, EPD_BUSY,
                digitalRead(EPD_BUSY) ? "HIGH" : "LOW",
                digitalRead(EPD_BUSY));
}

static void drawTestPattern() {
  const int16_t w = display.width();
  const int16_t h = display.height();

  Serial.printf("[EPD] Drawing test pattern (%dx%d)...\n", w, h);
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);

    // Outer frame (2px thick)
    display.drawRect(4, 4, w - 8, h - 8, GxEPD_BLACK);
    display.drawRect(8, 8, w - 16, h - 16, GxEPD_BLACK);

    // Corner labels to verify orientation & no clipping
    display.setTextColor(GxEPD_BLACK);
    display.setFont(&FreeMonoBold9pt7b);
    display.setCursor(20, 32);
    display.print("TL (0,0)");
    display.setCursor(w - 110, 32);
    display.print("TR");
    display.setCursor(20, h - 22);
    display.print("BL");
    display.setCursor(w - 125, h - 22);
    display.print("BR");

    // Header banner
    display.fillRect(24, 52, w - 48, 88, GxEPD_BLACK);
    display.setTextColor(GxEPD_WHITE);
    display.setFont(&FreeMonoBold18pt7b);
    display.setCursor(48, 108);
    display.print("GDEH0576T81 TEST OK");

    // Hardware details
    display.setTextColor(GxEPD_BLACK);
    display.setFont(&FreeMonoBold12pt7b);
    display.setCursor(40, 190);
    display.printf("Panel: 5.76\" BW  (%dx%d)", w, h);
    display.setCursor(40, 228);
    display.print("Controller: SSD2677 (DESPI-C02)");
    display.setCursor(40, 266);
    display.print("MCU: Seeed XIAO ESP32-S3 Plus");

    display.setFont(&FreeMonoBold9pt7b);
    display.setCursor(40, 314);
    display.printf("SPI  SCK=D8(GPIO%d) MISO=D9(GPIO%d) MOSI=D10(GPIO%d)",
                   SPI_SCK, SPI_MISO, SPI_MOSI);
    display.setCursor(40, 344);
    display.printf("EPD  CS=D11(GPIO%d) DC=D12(GPIO%d) RST=D13(GPIO%d) BUSY=D7(GPIO%d)",
                   EPD_CS, EPD_DC, EPD_RST, EPD_BUSY);
    display.setCursor(40, 374);
    display.printf("SD   CS=D15(GPIO%d) [held HIGH]", SD_CS);

    // Grayscale/dither & contrast test strip (checkerboard + solid bars)
    const int16_t barY = 420;
    const int16_t barH = 110;
    const int16_t barW = (w - 80) / 4;

    // 1. Solid Black
    display.fillRect(40, barY, barW, barH, GxEPD_BLACK);
    // 2. Dense Checkerboard (50% gray approximation)
    display.drawRect(40 + barW, barY, barW, barH, GxEPD_BLACK);
    for (int16_t y = barY + 2; y < barY + barH - 2; y += 2) {
      for (int16_t x = 40 + barW + 2 + ((y / 2) % 2) * 2; x < 40 + 2 * barW - 2; x += 4) {
        display.fillRect(x, y, 2, 2, GxEPD_BLACK);
      }
    }
    // 3. Diagonal Stripes
    display.drawRect(40 + 2 * barW, barY, barW, barH, GxEPD_BLACK);
    for (int16_t i = -barH; i < barW; i += 8) {
      display.drawLine(40 + 2 * barW + i, barY + barH - 1,
                       40 + 2 * barW + i + barH, barY, GxEPD_BLACK);
    }
    // 4. Solid White with border
    display.drawRect(40 + 3 * barW, barY, barW, barH, GxEPD_BLACK);

    display.setCursor(40, h - 60);
    display.print("Serial cmds: [r] redraw  [c] clear white  [b] fill black");
  } while (display.nextPage());

  display.hibernate();
  Serial.println("[EPD] Test pattern complete (display hibernated).");
}

static void fillScreenColor(uint16_t color, const char* label) {
  Serial.printf("[EPD] Filling screen %s...\n", label);
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(color);
  } while (display.nextPage());
  display.hibernate();
  Serial.printf("[EPD] Fill %s complete.\n", label);
}

void setup() {
  Serial.begin(115200);
  // Wait briefly for USB-CDC host to attach
  uint32_t start = millis();
  while (!Serial && (millis() - start < 3000)) {
    delay(10);
  }

  Serial.println("\n=== XIAO ESP32-S3 Plus ePaper Test (GDEH0576T81 / SSD2677) ===");

  // Deselect both SPI peripherals before initializing SPI
  pinMode(SD_CS, OUTPUT);
  digitalWrite(SD_CS, HIGH);
  pinMode(EPD_CS, OUTPUT);
  digitalWrite(EPD_CS, HIGH);
  pinMode(EPD_BUSY, INPUT);

  Serial.printf("[PIN] SCK=%d MISO=%d MOSI=%d | EPD CS=%d DC=%d RST=%d BUSY=%d | SD CS=%d (HIGH)\n",
                SPI_SCK, SPI_MISO, SPI_MOSI, EPD_CS, EPD_DC, EPD_RST, EPD_BUSY, SD_CS);
  printBusyState("Before init");

  SPI.begin(SPI_SCK, SPI_MISO, SPI_MOSI, EPD_CS);

  // init(serial_diag_bitrate, initial, reset_duration, pulldown_rst_mode)
  display.init(115200, true, 10, false);
  printBusyState("After init");

  // Default rotation 0 (landscape 920x680)
  display.setRotation(0);

  drawTestPattern();
}

void loop() {
  if (Serial.available()) {
    char c = (char)Serial.read();
    if (c == 'r' || c == 'R' || c == '\n' || c == '\r') {
      drawTestPattern();
    } else if (c == 'c' || c == 'C') {
      fillScreenColor(GxEPD_WHITE, "WHITE");
    } else if (c == 'b' || c == 'B') {
      fillScreenColor(GxEPD_BLACK, "BLACK");
    }
  }
  delay(20);
}
