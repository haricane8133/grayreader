# GrayReader wiring

This is the pinout **expected by the firmware**, not a continuity check of the assembled reader. It matches the `GRAYREADER` profile in [BoardConfig.h](firmware/CrossInk/freeink-sdk/libs/hardware/BoardConfig/include/BoardConfig.h) and the [combined](diagnostic_tests/combined_test/src/main.cpp) and [e-paper](diagnostic_tests/epaper_test/src/main.cpp) diagnostics. `D` labels refer to XIAO ESP32-S3 Plus pads; `B1`–`B6` are logical button names, not markings on the button PCB.

**Do not confuse D1 with D11.** D1/GPIO2 is the **B2 Confirm/Power input**, D11/GPIO38 is the **e-paper CS output**, and B1 Back is **D0/GPIO1**. If the harness looks swapped, disconnect battery power and USB, then verify continuity from the actual XIAO pads to DESPI-C02 CS and the button contacts. Do not connect a ground-switching button to D11.

### Wiring Diagram

```text
                        ┌──────────────────────────┐
                        │   XIAO ESP32-S3 Plus     │
                        │                          │
    ePaper SCK  ────────┼──► D8  (GPIO7)           │
    SD     SCK  ────────┘                          │
                        │                          │
    SD     MOSO (MISO) ─┼──► D9  (GPIO8)           │
                        │                          │
    ePaper SDI  ────────┼──► D10 (GPIO9)           │
    SD     MOSI ────────┘                          │
                        │                          │
    ePaper CS   ────────┼──► D11 (GPIO38)  [pad]   │
    ePaper D/C  ────────┼──► D12 (GPIO39)  [pad]   │
    ePaper RES  ────────┼──► D13 (GPIO40)  [pad]   │
    ePaper BUSY ────────┼──► D7  (GPIO44)          │
                        │                          │
    SD     CS   ────────┼──► D15 (GPIO42)  [pad]   │
                        │                          │
    Button 1    ────────┼──► D0  (GPIO1)           │
    Button 2    ────────┼──► D1  (GPIO2)           │
    Button 3    ────────┼──► D2  (GPIO3)*          │
    Button 4    ────────┼──► D3  (GPIO4)           │
    Button 5    ────────┼──► D4  (GPIO5)           │
    Button 6    ────────┼──► D5  (GPIO6)           │
                        │                          │
    [UNCONNECTED]      │    D16 (GPIO10)          │
    [UNCONNECTED]      │    D6 (GPIO43): UART0 TX │
    [DAMAGED PAD]       │    D14 (GPIO41): unused  │
    [FREE]              │    D17–D19 = SPI1 pads   │
                        └──────────────────────────┘

    * D2 (GPIO3) is a boot-strapping pin. Moving B3 to D17/GPIO13 is an
      option only if the firmware and diagnostic pin mappings are changed.
```

────────────────────────────────────────────────────────────────────────────────

### By Device

ePaper Breakout (DESPI-C02) — 6 signal pins

┌──────────────┬────────────┬────────┬────────────────────┐
│ Breakout Pin │ → XIAO Pin │ GPIO   │ Shared?            │
├──────────────┼────────────┼────────┼────────────────────┤
│ SCK          │ D8         │ GPIO7  │ Yes (with SD SCK)  │
├──────────────┼────────────┼────────┼────────────────────┤
│ SDI          │ D10        │ GPIO9  │ Yes (with SD MOSI) │
├──────────────┼────────────┼────────┼────────────────────┤
│ CS           │ D11 (pad)  │ GPIO38 │ No                 │
├──────────────┼────────────┼────────┼────────────────────┤
│ D/C          │ D12 (pad)  │ GPIO39 │ No                 │
├──────────────┼────────────┼────────┼────────────────────┤
│ RES          │ D13 (pad)  │ GPIO40 │ No                 │
├──────────────┼────────────┼────────┼────────────────────┤
│ BUSY         │ D7 (edge)  │ GPIO44 │ No                 │
└──────────────┴────────────┴────────┴────────────────────┘

D7 is normally UART0 RX. It is dedicated to BUSY here; use native USB for flashing and logs. Leave the damaged D14 pad disconnected.

SD Card Reader — 4 signal pins

┌───────────────┬────────────┬────────┬───────────────────────┐
│ SD Reader Pin │ → XIAO Pin │ GPIO   │ Shared?               │
├───────────────┼────────────┼────────┼───────────────────────┤
│ SCK           │ D8         │ GPIO7  │ Yes (with ePaper SCK) │
├───────────────┼────────────┼────────┼───────────────────────┤
│ MOSO (MISO)   │ D9         │ GPIO8  │ No                    │
├───────────────┼────────────┼────────┼───────────────────────┤
│ MOSI          │ D10        │ GPIO9  │ Yes (with ePaper SDI) │
├───────────────┼────────────┼────────┼───────────────────────┤
│ CS            │ D15 (pad)  │ GPIO42 │ No                    │
└───────────────┴────────────┴────────┴───────────────────────┘

6-button array — active-low inputs with pull-ups. Each button connects its signal to GND when pressed.

| Button | XIAO pad | GPIO | Default logical action |
| --- | --- | --- | --- |
| B1 | D0 | GPIO1 | Back |
| B2 | D1 | GPIO2 | Confirm (tap), Power/sleep/wake (hold) |
| B3 | D2 | GPIO3 | Up |
| B4 | D3 | GPIO4 | Down |
| B5 | D4 | GPIO5 | Left |
| B6 | D5 | GPIO6 | Right |
| Common | GND | — | Button ground; do not connect to 3V3 |

Power
- 3V3 & GND → e-paper breakout and SD card reader.
- GND → button array common.
- BAT+ / BAT− → battery via switch.
- Leave D16 / GPIO10 unconnected. Seeed labels it `ADC_BAT`, but the [Plus schematic](https://files.seeedstudio.com/wiki/SeeedStudio-XIAO-ESP32S3/res/XIAO_ESP32S3_Plus_V1.1_SCH_260115.pdf) does not show a divider from VBAT to GPIO10. Do not connect raw BAT+ to GPIO10.
