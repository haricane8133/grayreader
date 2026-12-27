# GrayReader

Custom DIY e-reader built with a Seeed Studio XIAO ESP32-S3 Plus, Good Display GDEH0576T81 (5.76", DESPI-C02), SPI SD card reader, and a 6-button array. See [wiring.md](wiring.md) for the pinout.

## CrossInk firmware

With the submodules initialized and PlatformIO installed, run from this directory:

```sh
pio run -d firmware/CrossInk -e grayreader
pio run -d firmware/CrossInk -e grayreader -t upload
```

| Button | Default action |
| --- | --- |
| B1 | Back: tap to go up one folder or return Home. In Browse Files, hold to toggle hidden folders. |
| B2 | Select/open: tap. Hold to sleep or wake. |
| B3 / B4 | Up / Down: move through menu items. |
| B5 / B6 | Left / Right, or the action shown at the bottom of the screen. |

B1–B6 refer to the switches wired to XIAO D0–D5 in [wiring.md](wiring.md), not the labels printed on the button PCB. With the default mapping, CrossInk’s bottom hints correspond to B1, B2, B5, and B6. B3 and B4 are vertical navigation keys, not extra slots in that strip.

### Transfer and read a book

- **microSD (simplest):** Power off the reader, copy an `.epub` or `.txt` file to the SD card, eject the card, then reinsert it before booting.
- **Wi-Fi (leave the card in):** On the reader select **Home → File Transfer → Join a Network** and join a 2.4 GHz network. Open the URL shown on the reader from a computer on that network. In **File Manager**, open the destination folder and drag in the book. Alternatively, select **Create Hotspot**, join `CrossPoint-Reader`, and open the displayed URL (typically `http://192.168.4.1/`). Exit File Transfer when done. GrayReader does not expose its microSD as a USB Drive.

### Sleep-screen wallpapers
### Sleep-screen wallpapers

The [wallpapers folder](wallpapers/) contains 60 device-ready **680×920, 1-bit BMPs**. The six files ending in `-ink.bmp` are higher-contrast versions of the matching wallpapers.

1. Power off the reader before removing its microSD card.
2. Copy the BMP files directly into `/.sleep/` at the card root. For example, use `/.sleep/26-coffee-in-bed.bmp`. CrossInk checks the visible `/sleep/` folder only if `/.sleep/` is absent. It does not search subfolders.
3. Eject and reinsert the card. Select **Settings → Display → Sleep Screen → Wallpaper → Custom** and leave **Cover Mode** on **Fit**. A fresh card defaults to **Dark** because CrossInk stores the settings in `/.crosspoint/`.
4. In **Browse Files**, hold B1 for one second to show hidden folders. Tap B2 to open `.sleep` and preview a BMP. Return home and hold B2 to test sleep.

CrossInk shuffles the images automatically in **Custom** mode unless a specific file is pinned. A previously selected sleep folder takes precedence over the default folders while it exists. With GrayReader’s default controls, holding B2 triggers sleep, so the default folder works without a long press on a folder.

On macOS, **⌘⇧.** shows hidden folders such as `.sleep`. No firmware reflash is needed.

The `*-qb-*` wallpapers feature seven drawings © Quentin Blake, from his [screen wallpapers](https://quentinblake.com/screen-wallpapers) and [colouring sheets](https://quentinblake.com/colouring-in). Third-party artwork remains subject to its original rights.

### Differential refresh bench test

The GrayReader panel driver uses GxEPD2's `drawNative(previous, current, …)` from the panel-specific 920×680 example for the differential waveform. It compares two whole-screen frames; it does not update just a rectangle.

To test that waveform, flash `diagnostic_tests/combined_test` to the reader and send `f` at 115200 baud. It draws a full baseline, alternates two high-contrast frames with SD reads between turns, and finally fully refreshes the last frame for comparison. Watch for flash, ghosting (old lines or blocks), shifts, or changes to the fixed border. The serial log includes timings and SD read results. Reflash CrossInk before testing books again.
