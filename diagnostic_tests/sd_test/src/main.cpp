#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <FS.h>

// Shared SPI bus (XIAO ESP32-S3 Plus)
static constexpr uint8_t SD_SCK  = 7;   // D8
static constexpr uint8_t SD_MISO = 8;   // D9  (labeled MOSO on breakout)
static constexpr uint8_t SD_MOSI = 9;   // D10
static constexpr uint8_t SD_CS   = 42;  // D15

// Keep ePaper deselected on the shared SPI bus
static constexpr uint8_t EPD_CS  = 38;  // D11

static constexpr char TEST_FILE[] = "/_sd_test.txt";
static constexpr char TEST_PAYLOAD[] = "grayreader SD card test OK\n";

static bool testDone = false;
static uint32_t lastRetryMs = 0;

static const char* cardTypeName(uint8_t type) {
  switch (type) {
    case CARD_MMC:  return "MMC";
    case CARD_SD:   return "SDSC";
    case CARD_SDHC: return "SDHC/SDXC";
    default:        return "UNKNOWN";
  }
}

static void listRootDir() {
  File root = SD.open("/");
  if (!root || !root.isDirectory()) {
    Serial.println("[FAIL] Could not open root directory '/'");
    return;
  }

  Serial.println("Root directory contents:");
  int count = 0;
  File entry = root.openNextFile();
  while (entry && count < 25) {
    if (entry.isDirectory()) {
      Serial.printf("  [DIR]  %s\n", entry.name());
    } else {
      Serial.printf("  [FILE] %s (%lu bytes)\n", entry.name(), static_cast<unsigned long>(entry.size()));
    }
    entry.close();
    ++count;
    entry = root.openNextFile();
  }
  if (count == 0) {
    Serial.println("  (empty)");
  } else if (entry) {
    Serial.println("  ... (more entries not shown)");
    entry.close();
  }
  root.close();
}

static bool runReadWriteTest() {
  if (SD.exists(TEST_FILE)) {
    SD.remove(TEST_FILE);
  }

  File f = SD.open(TEST_FILE, FILE_WRITE);
  if (!f) {
    Serial.printf("[FAIL] Could not open %s for writing\n", TEST_FILE);
    return false;
  }
  size_t written = f.print(TEST_PAYLOAD);
  f.close();

  size_t expectedLen = strlen(TEST_PAYLOAD);
  if (written != expectedLen) {
    Serial.printf("[FAIL] Wrote %u bytes, expected %u\n",
                  static_cast<unsigned>(written), static_cast<unsigned>(expectedLen));
    return false;
  }
  Serial.printf("[OK]   Wrote %u bytes to %s\n", static_cast<unsigned>(written), TEST_FILE);

  f = SD.open(TEST_FILE, FILE_READ);
  if (!f) {
    Serial.printf("[FAIL] Could not reopen %s for reading\n", TEST_FILE);
    return false;
  }
  String readBack = f.readString();
  f.close();

  if (readBack != TEST_PAYLOAD) {
    Serial.printf("[FAIL] Read mismatch! Got: '%s'\n", readBack.c_str());
    return false;
  }
  Serial.printf("[OK]   Read back and verified %s\n", TEST_FILE);

  if (!SD.remove(TEST_FILE)) {
    Serial.printf("[WARN] Could not delete %s\n", TEST_FILE);
    return false;
  }
  Serial.printf("[OK]   Deleted %s\n", TEST_FILE);
  return true;
}

static bool runSdTest() {
  Serial.println();
  Serial.println("--- Attempting SD mount ---");
  SD.end();

  // Ensure both SPI devices start deselected
  digitalWrite(EPD_CS, HIGH);
  digitalWrite(SD_CS, HIGH);
  delay(10);

  uint32_t freqs[] = {4000000, 1000000};
  bool mounted = false;
  uint32_t usedFreq = 0;

  for (uint32_t freq : freqs) {
    Serial.printf("Trying SD.begin(CS=%u, freq=%lu Hz)... ", SD_CS, static_cast<unsigned long>(freq));
    if (SD.begin(SD_CS, SPI, freq)) {
      mounted = true;
      usedFreq = freq;
      Serial.println("OK!");
      break;
    }
    Serial.println("failed");
    SD.end();
    delay(100);
  }

  if (!mounted) {
    Serial.println("[FAIL] SD card mount failed.");
    Serial.println("Check: card inserted (FAT32), SCK=D8, MISO(MOSO)=D9, MOSI=D10, CS=D15, 3.3V & GND.");
    return false;
  }

  uint8_t cardType = SD.cardType();
  if (cardType == CARD_NONE) {
    Serial.println("[FAIL] No SD card detected.");
    return false;
  }

  uint64_t cardSizeMB = SD.cardSize() / (1024ULL * 1024ULL);
  uint64_t totalMB = SD.totalBytes() / (1024ULL * 1024ULL);
  uint64_t usedMB = SD.usedBytes() / (1024ULL * 1024ULL);

  Serial.printf("[OK]   Mounted at %lu Hz\n", static_cast<unsigned long>(usedFreq));
  Serial.printf("  Card Type : %s\n", cardTypeName(cardType));
  Serial.printf("  Card Size : %llu MB\n", cardSizeMB);
  Serial.printf("  Total     : %llu MB\n", totalMB);
  Serial.printf("  Used      : %llu MB\n", usedMB);

  listRootDir();

  bool rwOk = runReadWriteTest();
  Serial.printf("=== SD TEST RESULT: %s ===\n", rwOk ? "PASS" : "FAIL");
  Serial.println("Send 'r' (or Enter) to re-run test.");
  return true;
}

void setup() {
  Serial.begin(115200);
  uint32_t start = millis();
  while (!Serial && (millis() - start) < 4000) {
    delay(10);
  }

  pinMode(EPD_CS, OUTPUT);
  digitalWrite(EPD_CS, HIGH);

  pinMode(SD_CS, OUTPUT);
  digitalWrite(SD_CS, HIGH);

  SPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);

  Serial.println();
  Serial.println("=== XIAO ESP32-S3 Plus SD Card Test ===");
  Serial.printf("  SCK  -> D8  (GPIO%u) [shared]\n", SD_SCK);
  Serial.printf("  MISO -> D9  (GPIO%u) [MOSO on breakout]\n", SD_MISO);
  Serial.printf("  MOSI -> D10 (GPIO%u) [shared]\n", SD_MOSI);
  Serial.printf("  CS   -> D15 (GPIO%u)\n", SD_CS);
  Serial.printf("  EPD_CS held HIGH -> D11 (GPIO%u)\n", EPD_CS);

  testDone = runSdTest();
  lastRetryMs = millis();
}

void loop() {
  if (Serial.available()) {
    while (Serial.available()) {
      Serial.read();
    }
    testDone = runSdTest();
    lastRetryMs = millis();
  } else if (!testDone && (millis() - lastRetryMs) >= 3000) {
    testDone = runSdTest();
    lastRetryMs = millis();
  }

  delay(50);
}
