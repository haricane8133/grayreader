#include <Arduino.h>
#include <atomic>
#include <cstdlib>
#include <cstring>
#include <SPI.h>
#include <SD.h>
#include <FS.h>
#include <GxEPD2_BW.h>
#include <Fonts/FreeMonoBold9pt7b.h>
#include <Fonts/FreeMonoBold12pt7b.h>
#include <Fonts/FreeMonoBold18pt7b.h>

// Shared SPI bus (XIAO ESP32-S3 Plus)
static constexpr uint8_t SPI_SCK  = 7;   // D8  (shared: ePaper SCK + SD SCK)
static constexpr uint8_t SPI_MISO = 8;   // D9  (SD MISO / "MOSO")
static constexpr uint8_t SPI_MOSI = 9;   // D10 (shared: ePaper SDI + SD MOSI)

// ePaper (DESPI-C02) control pins
static constexpr uint8_t EPD_CS   = 38;  // D11
static constexpr uint8_t EPD_DC   = 39;  // D12
static constexpr uint8_t EPD_RST  = 40;  // D13
static constexpr uint8_t EPD_BUSY = 44;  // D7 (GPIO41/D14 pad damaged)

// SD card CS
static constexpr uint8_t SD_CS    = 42;  // D15

static constexpr char DIAG_FILE[] = "/_combined_diag.txt";
static constexpr uint32_t DEBOUNCE_MS = 25;
static constexpr size_t MAX_FILES_DISPLAY = 6;

GxEPD2_BW<GxEPD2_576_GDEH0576T81, GxEPD2_576_GDEH0576T81::HEIGHT> display(
    GxEPD2_576_GDEH0576T81(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));

struct Button {
  const char* label;
  const char* xiaoPin;
  uint8_t gpio;
  bool lastRaw;
  bool stable;
  uint32_t lastChangeMs;
  uint32_t pressCount;
};

static Button buttons[] = {
  {"B1", "D0", 1, HIGH, HIGH, 0, 0},
  {"B2", "D1", 2, HIGH, HIGH, 0, 0},
  {"B3", "D2", 3, HIGH, HIGH, 0, 0},
  {"B4", "D3", 4, HIGH, HIGH, 0, 0},
  {"B5", "D4", 5, HIGH, HIGH, 0, 0},
  {"B6", "D5", 6, HIGH, HIGH, 0, 0},
};
static constexpr size_t NUM_BUTTONS = sizeof(buttons) / sizeof(buttons[0]);

struct DiagState {
  bool sdMounted = false;
  bool sdRwOk = false;
  uint32_t sdFreqHz = 0;
  String sdType = "NONE";
  uint64_t sdCardMB = 0;
  uint64_t sdUsedMB = 0;
  int totalRootEntries = 0;
  String rootEntries[32];
  int entryPage = 0;

  bool spiStressOk = false;
  int spiStressPasses = 0;
  int spiStressTotal = 0;

  uint32_t epdRefreshCount = 0;
  String lastAction = "Boot diagnostic";
  String lastButton = "None";
};

static DiagState state;

static const char* cardTypeName(uint8_t type) {
  switch (type) {
    case CARD_MMC:  return "MMC";
    case CARD_SD:   return "SDSC";
    case CARD_SDHC: return "SDHC/SDXC";
    default:        return "UNKNOWN";
  }
}

static void selectDeviceNone() {
  digitalWrite(EPD_CS, HIGH);
  digitalWrite(SD_CS, HIGH);
}

static void beginSdTransaction() {
  digitalWrite(EPD_CS, HIGH);
}

static void beginEpdTransaction() {
  digitalWrite(SD_CS, HIGH);
}

static bool sdReadWriteCheck(uint32_t cycleTag) {
  beginSdTransaction();
  if (!state.sdMounted) {
    return false;
  }

  String payload = String("grayreader shared SPI ok #") + String(cycleTag) + "\n";

  if (SD.exists(DIAG_FILE)) {
    SD.remove(DIAG_FILE);
  }

  File f = SD.open(DIAG_FILE, FILE_WRITE);
  if (!f) {
    Serial.printf("[SD] FAIL open write %s\n", DIAG_FILE);
    selectDeviceNone();
    return false;
  }
  size_t written = f.print(payload);
  f.close();
  if (written != payload.length()) {
    Serial.printf("[SD] FAIL write length %u != %u\n",
                  static_cast<unsigned>(written), static_cast<unsigned>(payload.length()));
    selectDeviceNone();
    return false;
  }

  f = SD.open(DIAG_FILE, FILE_READ);
  if (!f) {
    Serial.printf("[SD] FAIL open read %s\n", DIAG_FILE);
    selectDeviceNone();
    return false;
  }
  String readBack = f.readString();
  f.close();

  bool match = (readBack == payload);
  if (!match) {
    Serial.printf("[SD] FAIL verify mismatch: got '%s'\n", readBack.c_str());
  }

  SD.remove(DIAG_FILE);
  selectDeviceNone();
  return match;
}

static bool mountAndScanSd() {
  Serial.println("[SD] Mounting on shared SPI bus...");
  beginSdTransaction();
  SD.end();
  delay(10);

  uint32_t freqs[] = {4000000, 1000000};
  bool mounted = false;
  uint32_t usedFreq = 0;

  for (uint32_t freq : freqs) {
    Serial.printf("[SD]   Trying %lu Hz... ", static_cast<unsigned long>(freq));
    if (SD.begin(SD_CS, SPI, freq)) {
      mounted = true;
      usedFreq = freq;
      Serial.println("OK");
      break;
    }
    Serial.println("fail");
    SD.end();
    delay(80);
  }

  state.sdMounted = mounted;
  state.sdFreqHz = usedFreq;
  state.totalRootEntries = 0;
  state.entryPage = 0;

  if (!mounted) {
    state.sdType = "NONE";
    state.sdCardMB = 0;
    state.sdUsedMB = 0;
    state.sdRwOk = false;
    selectDeviceNone();
    return false;
  }

  uint8_t type = SD.cardType();
  state.sdType = cardTypeName(type);
  state.sdCardMB = SD.cardSize() / (1024ULL * 1024ULL);
  state.sdUsedMB = SD.usedBytes() / (1024ULL * 1024ULL);

  File root = SD.open("/");
  if (root && root.isDirectory()) {
    File entry = root.openNextFile();
    while (entry) {
      if (state.totalRootEntries < 32) {
        String label = entry.isDirectory() ? "[D] " : "[F] ";
        label += entry.name();
        if (!entry.isDirectory()) {
          label += " (" + String(static_cast<unsigned long>(entry.size())) + "B)";
        }
        state.rootEntries[state.totalRootEntries] = label;
      }
      state.totalRootEntries++;
      entry.close();
      entry = root.openNextFile();
    }
    root.close();
  }

  state.sdRwOk = sdReadWriteCheck(millis());
  selectDeviceNone();

  Serial.printf("[SD] Type=%s Size=%lluMB Used=%lluMB Files=%d R/W=%s\n",
                state.sdType.c_str(), state.sdCardMB, state.sdUsedMB,
                state.totalRootEntries, state.sdRwOk ? "PASS" : "FAIL");
  return mounted;
}

static void drawDashboard(const char* bannerNote = nullptr) {
  const int16_t w = display.width();
  const int16_t h = display.height();

  Serial.printf("[EPD] Rendering dashboard (#%lu)...\n",
                static_cast<unsigned long>(state.epdRefreshCount + 1));

  beginEpdTransaction();
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);

    // Outer frame
    display.drawRect(4, 4, w - 8, h - 8, GxEPD_BLACK);
    display.drawRect(6, 6, w - 12, h - 12, GxEPD_BLACK);

    // Header banner
    display.fillRect(16, 16, w - 32, 68, GxEPD_BLACK);
    display.setTextColor(GxEPD_WHITE);
    display.setFont(&FreeMonoBold18pt7b);
    display.setCursor(32, 60);
    display.print("GRAYREADER COMBINED DIAGNOSTIC");

    // Top metadata line
    display.setTextColor(GxEPD_BLACK);
    display.setFont(&FreeMonoBold9pt7b);
    display.setCursor(24, 108);
    display.printf("Action: %s", bannerNote ? bannerNote : state.lastAction.c_str());
    display.setCursor(w - 250, 108);
    display.printf("Refresh #%lu", static_cast<unsigned long>(state.epdRefreshCount + 1));

    display.drawLine(16, 120, w - 16, 120, GxEPD_BLACK);

    // Left column: Hardware & Shared SPI status
    int16_t colX = 24;
    int16_t y = 150;
    display.setFont(&FreeMonoBold12pt7b);
    display.setCursor(colX, y);
    display.print("1. SHARED SPI & SD CARD");

    display.setFont(&FreeMonoBold9pt7b);
    y += 28;
    display.setCursor(colX, y);
    display.printf("SPI Bus : SCK=D8 MISO=D9 MOSI=D10");
    y += 24;
    display.setCursor(colX, y);
    display.printf("SD Card : %s  (%s, %lu Hz)",
                   state.sdMounted ? "MOUNTED" : "FAIL",
                   state.sdType.c_str(),
                   static_cast<unsigned long>(state.sdFreqHz));
    y += 24;
    display.setCursor(colX, y);
    display.printf("Capacity: %llu MB  |  Used: %llu MB", state.sdCardMB, state.sdUsedMB);
    y += 24;
    display.setCursor(colX, y);
    display.printf("SD R/W  : %s  (%s)", state.sdRwOk ? "PASS" : "FAIL", DIAG_FILE);
    y += 24;
    display.setCursor(colX, y);
    display.printf("Stress  : %s (%d/%d SD<->EPD cycles)",
                   state.spiStressTotal == 0 ? "NOT RUN" : (state.spiStressOk ? "PASS" : "FAIL"),
                   state.spiStressPasses, state.spiStressTotal);

    // ePaper summary
    y += 38;
    display.setFont(&FreeMonoBold12pt7b);
    display.setCursor(colX, y);
    display.print("2. EPAPER");
    display.setFont(&FreeMonoBold9pt7b);
    y += 28;
    display.setCursor(colX, y);
    display.printf("Panel   : GDEH0576T81 %dx%d (SSD2677)", w, h);
    y += 24;
    display.setCursor(colX, y);
    display.printf("CS Pins : EPD=D11(38) SD=D15(42)");
    y += 24;
    display.setCursor(colX, y);
    display.print("Battery level: not wired");

    // Right column: SD Root Directory Listing
    int16_t rightX = 485;
    display.drawLine(468, 128, 468, 412, GxEPD_BLACK);
    display.setFont(&FreeMonoBold12pt7b);
    display.setCursor(rightX, 150);
    display.printf("SD ROOT (%d items)", state.totalRootEntries);

    display.setFont(&FreeMonoBold9pt7b);
    int startIdx = state.entryPage * MAX_FILES_DISPLAY;
    if (startIdx >= state.totalRootEntries) {
      startIdx = 0;
    }
    int ry = 180;
    if (!state.sdMounted) {
      display.setCursor(rightX, ry);
      display.print("(SD card not mounted)");
    } else if (state.totalRootEntries == 0) {
      display.setCursor(rightX, ry);
      display.print("(empty root directory)");
    } else {
      for (int i = 0; i < static_cast<int>(MAX_FILES_DISPLAY); ++i) {
        int idx = startIdx + i;
        if (idx >= state.totalRootEntries || idx >= 32) {
          break;
        }
        String line = state.rootEntries[idx];
        if (line.length() > 33) {
          line = line.substring(0, 30) + "...";
        }
        display.setCursor(rightX, ry);
        display.print(line.c_str());
        ry += 26;
      }
      int totalPages = (min(state.totalRootEntries, 32) + MAX_FILES_DISPLAY - 1) / MAX_FILES_DISPLAY;
      display.setCursor(rightX, 380);
      display.printf("Page %d/%d  (B4 = next)", state.entryPage + 1, max(1, totalPages));
    }

    display.drawLine(16, 420, w - 16, 420, GxEPD_BLACK);

    // 6-Button interactive status grid
    display.setFont(&FreeMonoBold12pt7b);
    display.setCursor(24, 452);
    display.printf("3. 6-BUTTON ARRAY   (Last: %s)", state.lastButton.c_str());

    const int16_t boxGap = 12;
    const int16_t boxW = (w - 48 - 5 * boxGap) / 6;
    const int16_t boxH = 86;
    const int16_t boxY = 472;
    const char* btnRole[6] = {"SD+Redraw", "SPI Stress", "Redraw", "SD Page", "Clear WHT", "Pattern"};

    for (size_t i = 0; i < NUM_BUTTONS; ++i) {
      int16_t bx = 24 + static_cast<int16_t>(i) * (boxW + boxGap);
      bool isLast = (state.lastButton == buttons[i].label);
      if (isLast) {
        display.fillRect(bx, boxY, boxW, boxH, GxEPD_BLACK);
        display.setTextColor(GxEPD_WHITE);
      } else {
        display.drawRect(bx, boxY, boxW, boxH, GxEPD_BLACK);
        display.setTextColor(GxEPD_BLACK);
      }
      display.setFont(&FreeMonoBold9pt7b);
      display.setCursor(bx + 10, boxY + 24);
      display.printf("%s (%s)", buttons[i].label, buttons[i].xiaoPin);
      display.setCursor(bx + 10, boxY + 48);
      display.printf("Cnt: %lu", static_cast<unsigned long>(buttons[i].pressCount));
      display.setCursor(bx + 10, boxY + 72);
      display.print(btnRole[i]);
    }

    display.setTextColor(GxEPD_BLACK);
    display.setFont(&FreeMonoBold9pt7b);
    display.setCursor(24, h - 32);
    display.print("Serial: [r] dashboard [s] stress [p] pattern [f] differential [n] noise");
  } while (display.nextPage());

  display.hibernate();
  selectDeviceNone();
  state.epdRefreshCount++;
  Serial.println("[EPD] Dashboard complete (hibernated).");
}

static void drawPattern() {
  const int16_t w = display.width();
  const int16_t h = display.height();
  Serial.println("[EPD] Drawing checkerboard/contrast pattern...");

  beginEpdTransaction();
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
    display.drawRect(4, 4, w - 8, h - 8, GxEPD_BLACK);

    const int16_t barY = 80;
    const int16_t barH = 440;
    const int16_t barW = (w - 80) / 4;

    // 1. Solid Black
    display.fillRect(40, barY, barW, barH, GxEPD_BLACK);
    // 2. Dense Checkerboard
    display.drawRect(40 + barW, barY, barW, barH, GxEPD_BLACK);
    for (int16_t y = barY + 2; y < barY + barH - 2; y += 2) {
      for (int16_t x = 40 + barW + 2 + ((y / 2) % 2) * 2; x < 40 + 2 * barW - 2; x += 4) {
        display.fillRect(x, y, 2, 2, GxEPD_BLACK);
      }
    }
    // 3. Diagonal stripes
    display.drawRect(40 + 2 * barW, barY, barW, barH, GxEPD_BLACK);
    for (int16_t i = -barH; i < barW; i += 10) {
      display.drawLine(40 + 2 * barW + i, barY + barH - 1,
                       40 + 2 * barW + i + barH, barY, GxEPD_BLACK);
    }
    // 4. White
    display.drawRect(40 + 3 * barW, barY, barW, barH, GxEPD_BLACK);

    display.setTextColor(GxEPD_BLACK);
    display.setFont(&FreeMonoBold12pt7b);
    display.setCursor(40, 52);
    display.print("CONTRAST / DITHER PATTERN  (press B1 or B3 to return)");
  } while (display.nextPage());

  display.hibernate();
  selectDeviceNone();
  state.epdRefreshCount++;
  Serial.println("[EPD] Pattern complete.");
}

static void fillScreenColor(uint16_t color, const char* label) {
  Serial.printf("[EPD] Filling screen %s...\n", label);
  beginEpdTransaction();
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(color);
  } while (display.nextPage());
  display.hibernate();
  selectDeviceNone();
  state.epdRefreshCount++;
  Serial.printf("[EPD] Fill %s complete.\n", label);
}

struct NoiseStats {
  uint32_t transitions = 0;
  uint32_t presses = 0;
  uint32_t longestLowMs = 0;
  uint32_t lowSince = 0;
  bool low = false;
  bool counted = false;
};

struct NoiseProbe {
  std::atomic<bool> stop{false};
  TaskHandle_t owner = nullptr;
  NoiseStats stats[NUM_BUTTONS];
};

static void sampleNoise(void* arg) {
  auto& probe = *static_cast<NoiseProbe*>(arg);
  while (!probe.stop.load()) {
    const uint32_t now = millis();
    for (size_t i = 0; i < NUM_BUTTONS; ++i) {
      auto& key = probe.stats[i];
      const bool low = digitalRead(buttons[i].gpio) == LOW;
      if (low != key.low) {
        ++key.transitions;
        if (low) {
          key.lowSince = now;
          key.counted = false;
        } else {
          // The release can be the first sample beyond the debounce threshold.
          const uint32_t age = now - key.lowSince;
          key.longestLowMs = max(key.longestLowMs, age);
          if (!key.counted && age >= DEBOUNCE_MS) ++key.presses;
        }
        key.low = low;
      }
      if (low) {
        const uint32_t age = now - key.lowSince;
        key.longestLowMs = max(key.longestLowMs, age);
        if (!key.counted && age >= DEBOUNCE_MS) {
          ++key.presses;
          key.counted = true;
        }
      }
    }
    vTaskDelay(1);
  }
  xTaskNotifyGive(probe.owner);
  vTaskDelete(nullptr);
}

static bool watchNoise(const char* phase, void (*activity)()) {
  Serial.printf("[NOISE] Starting %s; leave all buttons untouched\n", phase);
  NoiseProbe probe;
  probe.owner = xTaskGetCurrentTaskHandle();
  if (xTaskCreate(sampleNoise, "noise-probe", 2048, &probe, 2, nullptr) != pdPASS) {
    Serial.println("[NOISE] Cannot start the sampler");
    return false;
  }
  activity();
  probe.stop.store(true);
  ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
  for (size_t i = 0; i < NUM_BUTTONS; ++i) {
    const auto& key = probe.stats[i];
    Serial.printf("[NOISE] %s %s/GPIO%u edges=%lu presses25ms=%lu longestLow=%lums\n", phase, buttons[i].label,
                  buttons[i].gpio, static_cast<unsigned long>(key.transitions), static_cast<unsigned long>(key.presses),
                  static_cast<unsigned long>(key.longestLowMs));
  }
  return true;
}

static bool readNoiseSector() {
  static uint8_t sector[512];
  beginSdTransaction();
  return SD.readRAW(sector, 0);  // exercise the shared SPI lines without writing to the card
}

static void runInputNoiseTest() {
  Serial.println("[NOISE] Do not touch the buttons until all four phases finish.");
  if (!watchNoise("idle", [] { delay(10000); })) return;
  if (state.sdMounted) {
    if (!watchNoise("sd-only", [] {
          unsigned failures = 0;
          for (unsigned i = 0; i < 100; ++i) {
            failures += !readNoiseSector();
            delay(100);
          }
          Serial.printf("[NOISE] SD-only: %u/100 reads failed\n", failures);
        })) return;
  } else {
    Serial.println("[NOISE] SD card not mounted; skipping SD phases");
  }
  if (!watchNoise("display-only", [] {
        for (unsigned i = 0; i < 6; ++i) {
          fillScreenColor(i % 2 ? GxEPD_WHITE : GxEPD_BLACK, i % 2 ? "WHITE" : "BLACK");
          delay(250);
        }
      })) return;
  if (state.sdMounted && !watchNoise("interleaved", [] {
        unsigned failures = 0;
        for (unsigned i = 0; i < 6; ++i) {
          for (unsigned r = 0; r < 10; ++r) failures += !readNoiseSector();
          fillScreenColor(i % 2 ? GxEPD_WHITE : GxEPD_BLACK, i % 2 ? "WHITE" : "BLACK");
          delay(250);
        }
        Serial.printf("[NOISE] Interleaved: %u/60 reads failed\n", failures);
      })) return;
  // The ordinary handler was stopped during the measurements; don't act on
  // levels that carried over from the diagnostic phases.
  for (auto& button : buttons) {
    button.lastRaw = button.stable = digitalRead(button.gpio);
    button.lastChangeMs = millis();
  }
  Serial.println("[NOISE] Done. Send r to restore the dashboard.");
}

// Native 1bpp frames: a fixed border/corner mark exposes shifts and changes to
// unchanged ink. Alternating line groups and swapped solid patches test both
// black-to-white erasure and white-to-black drawing.
static void makeRefreshFrame(uint8_t* frame, bool alternate) {
  constexpr size_t stride = GxEPD2_576_GDEH0576T81::WIDTH / 8;
  constexpr size_t height = GxEPD2_576_GDEH0576T81::HEIGHT;
  memset(frame, 0xFF, stride * height);
  for (size_t y = 24; y < height - 24; ++y) {
    uint8_t* row = frame + y * stride;
    row[3] = row[stride - 4] = 0;
    if (y == 24 || y == height - 25) memset(row + 3, 0, stride - 6);
    if (y >= 40 && y < 64) memset(row + 5, 0, 7);
    if (y >= 96 && y < height - 136 && (y + (alternate ? 8 : 0)) % 16 < 3) {
      memset(row + 8, 0, (alternate ? 60 : 90) - (y / 16 % 3) * 8);
    }
    if (y >= height - 116 && y < height - 48) memset(row + (alternate ? 76 : 12), 0, 24);
  }
}

static void runDifferentialRefreshTest() {
  constexpr int16_t width = GxEPD2_576_GDEH0576T81::WIDTH;
  constexpr int16_t height = GxEPD2_576_GDEH0576T81::HEIGHT;
  constexpr size_t frameBytes = (width / 8) * height;
  constexpr unsigned turns = 11;
  // The SSD2677 differential path packs old and new pixels into the same RAM
  // write. Use two deterministic images in PSRAM for this diagnostic only.
  auto* first = static_cast<uint8_t*>(ps_malloc(2 * frameBytes));
  if (!first) {
    Serial.println("[DIFF] Unable to allocate test frames in PSRAM");
    return;
  }
  auto* second = first + frameBytes;
  makeRefreshFrame(first, false);
  makeRefreshFrame(second, true);

  auto& panel = display.epd2;
  auto full = [&](const uint8_t* frame, const char* phase) {
    beginEpdTransaction();
    panel.hibernate();
    const auto start = millis();
    panel.writeImageForFullRefresh(frame, 0, 0, width, height);
    panel.refresh(false);
    panel.powerOff();
    Serial.printf("[DIFF] %s full: %lu ms\n", phase, static_cast<unsigned long>(millis() - start));
    selectDeviceNone();
  };
  Serial.println("[DIFF] Watch the border, old lines and solid patches. Leave buttons untouched.");
  full(first, "Baseline");
  delay(1300);
  const uint8_t* previous = first;
  unsigned sdFailures = 0;
  for (unsigned turn = 1; turn <= turns; ++turn) {
    const uint8_t* next = previous == first ? second : first;
    if (state.sdMounted && !readNoiseSector()) ++sdFailures;
    beginEpdTransaction();
    const auto start = millis();
    // Same panel-specific old/new API as GxEPD2's 920x680 example. Turn
    // off the drive voltages, but don't hibernate between fast frames.
    panel.drawNative(previous, next, 0, 0, width, height);
    panel.powerOff();
    selectDeviceNone();
    Serial.printf("[DIFF] Turn %u/%u (page %c): %lu ms\n", turn, turns, next == first ? 'A' : 'B',
                  static_cast<unsigned long>(millis() - start));
    previous = next;
    delay(1300);
  }
  Serial.println("[DIFF] Comparing the same page before and after a full cleanup refresh.");
  delay(2500);
  full(previous, "Cleanup");
  panel.hibernate();
  selectDeviceNone();
  free(first);
  if (state.sdMounted) Serial.printf("[DIFF] Shared SPI: %u/%u SD reads failed\n", sdFailures, turns);
  for (auto& button : buttons) {
    button.lastRaw = button.stable = digitalRead(button.gpio);
    button.lastChangeMs = millis();
  }
  Serial.println("[DIFF] Done. Check the glass for ghosting/shift; send r for the dashboard.");
}

static void runSharedSpiStressTest() {
  Serial.println("\n=== Running Shared SPI Stress Test (SD <-> ePaper) ===");
  constexpr int CYCLES = 5;
  int passed = 0;

  for (int i = 1; i <= CYCLES; ++i) {
    bool ok = sdReadWriteCheck(1000 + i);
    Serial.printf("[STRESS] Cycle %d/%d SD R/W: %s\n", i, CYCLES, ok ? "PASS" : "FAIL");
    if (ok) {
      passed++;
    }
    delay(20);
  }

  state.spiStressPasses = passed;
  state.spiStressTotal = CYCLES;
  state.spiStressOk = (passed == CYCLES);
  state.lastAction = String("SPI stress ") + String(passed) + "/" + String(CYCLES);
  drawDashboard(state.lastAction.c_str());

  // One more SD verify AFTER the ePaper refresh to prove ePaper didn't corrupt SD
  bool postOk = sdReadWriteCheck(9999);
  Serial.printf("[STRESS] Post-ePaper SD R/W check: %s\n", postOk ? "PASS" : "FAIL");
  if (!postOk) {
    state.sdRwOk = false;
    state.spiStressOk = false;
  }
  Serial.printf("=== Stress Result: %s (%d/%d, post=%s) ===\n",
                state.spiStressOk ? "PASS" : "FAIL", passed, CYCLES,
                postOk ? "PASS" : "FAIL");
}

static void handleButtonPress(size_t idx) {
  Button& b = buttons[idx];
  b.pressCount++;
  state.lastButton = b.label;
  Serial.printf("[BTN] %s (%s/GPIO%u) pressed (count=%lu)\n",
                b.label, b.xiaoPin, b.gpio, static_cast<unsigned long>(b.pressCount));

  switch (idx) {
    case 0: // B1: Re-run SD mount/RW + redraw dashboard
      state.lastAction = "B1: SD R/W + Redraw";
      mountAndScanSd();
      drawDashboard();
      break;
    case 1: // B2: Shared SPI stress test
      runSharedSpiStressTest();
      break;
    case 2: // B3: Redraw dashboard (show updated counters)
      state.lastAction = "B3: Redraw";
      drawDashboard();
      break;
    case 3: { // B4: Next SD file page
      int totalPages = (min(state.totalRootEntries, 32) + MAX_FILES_DISPLAY - 1) / MAX_FILES_DISPLAY;
      if (totalPages > 1) {
        state.entryPage = (state.entryPage + 1) % totalPages;
      } else {
        state.entryPage = 0;
      }
      state.lastAction = String("B4: SD page ") + String(state.entryPage + 1);
      drawDashboard();
      break;
    }
    case 4: // B5: Clear white
      state.lastAction = "B5: Clear White";
      fillScreenColor(GxEPD_WHITE, "WHITE");
      break;
    case 5: // B6: Pattern
      state.lastAction = "B6: Contrast Pattern";
      drawPattern();
      break;
  }
}

void setup() {
  Serial.begin(115200);
  uint32_t start = millis();
  while (!Serial && (millis() - start) < 3500) {
    delay(10);
  }

  Serial.println("\n====================================================");
  Serial.println("=== XIAO ESP32-S3 Plus Combined Diagnostic Test ===");
  Serial.println("====================================================");

  // Deselect both SPI devices BEFORE starting SPI
  pinMode(EPD_CS, OUTPUT);
  pinMode(SD_CS, OUTPUT);
  selectDeviceNone();
  pinMode(EPD_BUSY, INPUT);

  for (size_t i = 0; i < NUM_BUTTONS; ++i) {
    pinMode(buttons[i].gpio, INPUT_PULLUP);
  }
  delay(20);
  uint32_t now = millis();
  for (size_t i = 0; i < NUM_BUTTONS; ++i) {
    bool raw = digitalRead(buttons[i].gpio);
    buttons[i].lastRaw = raw;
    buttons[i].stable = raw;
    buttons[i].lastChangeMs = now;
  }

  // Start shared SPI bus once
  SPI.begin(SPI_SCK, SPI_MISO, SPI_MOSI, SD_CS);
  Serial.printf("[SPI] SCK=D8(%u) MISO=D9(%u) MOSI=D10(%u) | EPD_CS=D11(%u) SD_CS=D15(%u)\n",
                SPI_SCK, SPI_MISO, SPI_MOSI, EPD_CS, SD_CS);

  // 1. Mount & verify SD card first
  mountAndScanSd();

  // 2. Initialize ePaper on the same SPI bus
  Serial.println("[EPD] Initializing GDEH0576T81...");
  beginEpdTransaction();
  display.init(115200, true, 10, false);
  display.setRotation(0);
  selectDeviceNone();

  // 3. Verify SD STILL works after ePaper init
  bool postInitSdOk = sdReadWriteCheck(42);
  Serial.printf("[SHARED] Post-EPD-init SD R/W: %s\n", postInitSdOk ? "PASS" : "FAIL");
  state.sdRwOk = state.sdRwOk && postInitSdOk;

  // 4. Run initial dashboard render
  state.spiStressPasses = postInitSdOk ? 1 : 0;
  state.spiStressTotal = 1;
  state.spiStressOk = postInitSdOk;
  drawDashboard("Boot diagnostic complete");

  // 5. One final SD check after first full ePaper refresh
  bool postRenderSdOk = sdReadWriteCheck(99);
  Serial.printf("[SHARED] Post-EPD-refresh SD R/W: %s\n", postRenderSdOk ? "PASS" : "FAIL");
  Serial.println("\nReady! Press B1..B6 or send: [r] dashboard [s] stress [p] pattern [f] differential "
                 "[c] white [b] black [n] input noise");
}

void loop() {
  uint32_t now = millis();

  for (size_t i = 0; i < NUM_BUTTONS; ++i) {
    Button& b = buttons[i];
    bool raw = digitalRead(b.gpio);

    if (raw != b.lastRaw) {
      b.lastRaw = raw;
      b.lastChangeMs = now;
    }

    if ((now - b.lastChangeMs) >= DEBOUNCE_MS && raw != b.stable) {
      b.stable = raw;
      if (raw == LOW) {
        handleButtonPress(i);
      }
    }
  }

  if (Serial.available()) {
    char c = static_cast<char>(Serial.read());
    while (Serial.available()) {
      Serial.read();
    }
    if (c == 'n' || c == 'N') {
      runInputNoiseTest();
    } else if (c == 'f' || c == 'F') {
      runDifferentialRefreshTest();
    } else if (c == 'r' || c == 'R' || c == '\n' || c == '\r') {
      state.lastAction = "Serial: SD + Redraw";
      mountAndScanSd();
      drawDashboard();
    } else if (c == 's' || c == 'S') {
      runSharedSpiStressTest();
    } else if (c == 'p' || c == 'P') {
      state.lastAction = "Serial: Pattern";
      drawPattern();
    } else if (c == 'c' || c == 'C') {
      state.lastAction = "Serial: Clear White";
      fillScreenColor(GxEPD_WHITE, "WHITE");
    } else if (c == 'b' || c == 'B') {
      state.lastAction = "Serial: Fill Black";
      fillScreenColor(GxEPD_BLACK, "BLACK");
    }
  }

  delay(5);
}
