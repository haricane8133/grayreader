# GrayReader

Custom DIY e-reader built with a Seeed Studio XIAO ESP32-S3 Plus, Good Display GDEH0576T81 (5.76", DESPI-C02), SPI SD card reader, and a 6-button array.

## Layout
- `wiring.md` — finalized hardware pinout and wiring diagram.
- `diagnostic_tests/` — standalone PlatformIO tests (`button_test`, `sd_test`, `epaper_test`, `combined_test`).
- `firmware/` — firmware repositories (git submodules).
  - `firmware/CrossInk` — CrossInk fork (`grayreader` branch).
