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
    ePaper BUSY ────────┼──► D14 (GPIO41)  [pad]   │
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
    [FREE / DO NOT USE] │    D16 (GPIO10) = BAT ADC│
    [FREE]              │    D6/D7 = UART0 TX/RX   │
    [FREE]              │    D17–D19 = SPI1 pads   │
                        └──────────────────────────┘

    * D2 (GPIO3) is a boot-strapping pin (fine with button-to-GND + pull-up,
    or move Button 3 to D17 / GPIO13 to avoid it completely).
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
│ BUSY         │ D14 (pad)  │ GPIO41 │ No                 │
└──────────────┴────────────┴────────┴────────────────────┘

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

6-Button Array (7 pins) — 6 signal pins

┌────────────┬─────────────┬────────────────────┐
│ Button Pin │ → XIAO Pin  │ GPIO               │
├────────────┼─────────────┼────────────────────┤
│ Button 1   │ D0          │ GPIO1              │
├────────────┼─────────────┼────────────────────┤
│ Button 2   │ D1          │ GPIO2              │
├────────────┼─────────────┼────────────────────┤
│ Button 3   │ D2 (or D17) │ GPIO3 (or 13)      │
├────────────┼─────────────┼────────────────────┤
│ Button 4   │ D3          │ GPIO4              │
├────────────┼─────────────┼────────────────────┤
│ Button 5   │ D4          │ GPIO5              │
├────────────┼─────────────┼────────────────────┤
│ Button 6   │ D5          │ GPIO6              │
├────────────┼─────────────┼────────────────────┤
│ Common     │ GND         │ GND                │
└────────────┴─────────────┴────────────────────┘

Power
- 3V3 & GND → ePaper breakout, SD card reader, button array common
- BAT+ / BAT− → battery via switch (leave D16 / GPIO10 unconnected so onboard battery voltage sensing works)