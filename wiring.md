# GrayReader wiring

This is the pinout **expected by the firmware**, not a continuity check of the assembled reader. It matches the `GRAYREADER` profile in [BoardConfig.h](firmware/CrossInk/freeink-sdk/libs/hardware/BoardConfig/include/BoardConfig.h) and the [combined](diagnostic_tests/combined_test/src/main.cpp) and [e-paper](diagnostic_tests/epaper_test/src/main.cpp) diagnostics. `D` labels refer to XIAO ESP32-S3 Plus pads; `B1`–`B6` are logical button names, not markings on the button PCB.

**Do not confuse D1 with D11.** D1/GPIO2 is the **B2 Confirm/Power input**, D11/GPIO38 is the **e-paper CS output**, and B1 Back is **D0/GPIO1**. If the harness looks swapped, disconnect battery power and USB, then verify continuity from the actual XIAO pads to DESPI-C02 CS and the button contacts. Do not connect a ground-switching button to D11.

## Wiring diagram

```text
Peripheral signal             XIAO ESP32-S3 Plus
---------------------         ------------------
E-paper SCK + SD SCK    ────  D8  (GPIO7)
SD MOSO (MISO)          ────  D9  (GPIO8)
E-paper SDI + SD MOSI   ────  D10 (GPIO9)
E-paper CS              ────  D11 (GPIO38)
E-paper D/C             ────  D12 (GPIO39)
E-paper RES             ────  D13 (GPIO40)
E-paper BUSY            ────  D7  (GPIO44)
SD CS                   ────  D15 (GPIO42)
B1                      ────  D0  (GPIO1)
B2                      ────  D1  (GPIO2)
B3                      ────  D2  (GPIO3)
B4                      ────  D3  (GPIO4)
B5                      ────  D4  (GPIO5)
B6                      ────  D5  (GPIO6)
```

## Pinout by device

### E-paper breakout (DESPI-C02)

| Breakout pin | XIAO pin | GPIO | Shared with |
| --- | --- | --- | --- |
| SCK | D8 | GPIO7 | SD SCK |
| SDI | D10 | GPIO9 | SD MOSI |
| CS | D11 (pad) | GPIO38 | — |
| D/C | D12 (pad) | GPIO39 | — |
| RES | D13 (pad) | GPIO40 | — |
| BUSY | D7 (edge) | GPIO44 | — |

D7 is normally UART0 RX. It is dedicated to BUSY here; use native USB for flashing and logs.

### SD card reader

| SD reader pin | XIAO pin | GPIO | Shared with |
| --- | --- | --- | --- |
| SCK | D8 | GPIO7 | E-paper SCK |
| MOSO (MISO) | D9 | GPIO8 | — |
| MOSI | D10 | GPIO9 | E-paper SDI |
| CS | D15 (pad) | GPIO42 | — |

### Six-button array

The inputs are active-low with pull-ups. Each button connects its signal to GND when pressed.

| Button | XIAO pad | GPIO | Default logical action |
| --- | --- | --- | --- |
| B1 | D0 | GPIO1 | Back |
| B2 | D1 | GPIO2 | Confirm (tap), Power/sleep/wake (hold) |
| B3 | D2 | GPIO3 | Up |
| B4 | D3 | GPIO4 | Down |
| B5 | D4 | GPIO5 | Left |
| B6 | D5 | GPIO6 | Right |
| Common | GND | — | Button ground; do not connect to 3V3 |

**Boot note:** D2 (GPIO3) is a boot-strapping pin. Move B3 to D17 (GPIO13) only if you also update the firmware and diagnostic pin mappings.

## Power

| XIAO connection | Connect to |
| --- | --- |
| 3V3 and GND | E-paper breakout and SD card reader |
| GND | Button array common |
| BAT+ / BAT− | Battery via switch |

## Unused pins

| XIAO pin | GPIO | Notes |
| --- | --- | --- |
| D6 | GPIO43 | UART0 TX; leave disconnected. |
| D14 | GPIO41 | Damaged pad; leave disconnected. |
| D16 | GPIO10 | Leave disconnected; see battery note below. |
| D17–D19 | — | Free SPI1 pads. |

**Battery note:** Seeed labels D16 (GPIO10) `ADC_BAT`, but the [Plus schematic](https://files.seeedstudio.com/wiki/SeeedStudio-XIAO-ESP32S3/res/XIAO_ESP32S3_Plus_V1.1_SCH_260115.pdf) does not show a divider from VBAT to GPIO10. Do not connect raw BAT+ to GPIO10.
