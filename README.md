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

GrayReader uses black-and-white refreshes. Ordinary text page turns use a differential waveform, with a full cleanup at the configured **Settings → Display → Refresh Frequency** interval. Start with **5 pages**; pick **1 page** to use full refresh for every text page. Menus, images, sleep screens and the first text page without a known baseline use the full waveform. The battery indicator is hidden because this build has no battery voltage divider or fuel gauge.

### Transfer and read a book

- **microSD (simplest):** Power off the reader, copy a small DRM-free `.epub` or `.txt` to the card root or a `Books/` folder, eject the card, then reinsert it before booting.
- **Wi-Fi (leave the card in):** On the reader select **Home → File Transfer → Join a Network** and join a 2.4 GHz network. Open the URL shown on the reader from a computer on that network. In **File Manager**, open the destination folder and drag in the book. Alternatively, select **Create Hotspot**, join `CrossPoint-Reader`, and open the displayed URL (typically `http://192.168.4.1/`). Exit File Transfer when done. GrayReader does not expose its microSD as a USB Drive.

On the reader open **Browse Files**, highlight the book with B3/B4, and tap B2. In the book, B3/B4 turn pages by default. Try moving forward and back and sleeping and waking with a long B2 press.

### Sleep-screen wallpapers

The [wallpapers/](wallpapers/) folder contains 24 ready-to-use **680×920, 1-bit BMPs**.

1. Power off the reader before removing its microSD card.
2. Create a **`.sleep` folder at the card root** and copy the desired `wallpapers/*.bmp` files into it—not into `Books/`. Keep any existing wallpapers you want.
3. Eject/reinsert the card, then select **Settings → Display → Sleep Screen → Wallpaper → Custom**. Use **Fit** sizing and put the reader to sleep.

On macOS, **⌘⇧.** shows hidden folders such as `.sleep`. No firmware reflash is needed. See [previews and artwork notes](wallpapers/README.md); physical-panel appearance is not yet verified.

### Differential refresh bench test

The GrayReader panel driver uses GxEPD2's `drawNative(previous, current, …)` from the panel-specific 920×680 example for the differential waveform. It compares two whole-screen frames; it does not update just a rectangle.

To test that waveform, flash `diagnostic_tests/combined_test` to the reader and send `f` at 115200 baud. It draws a full baseline, alternates two high-contrast frames with SD reads between turns, and finally fully refreshes the last frame for comparison. Watch for flash, ghosting (old lines or blocks), shifts, or changes to the fixed border. The serial log includes timings and SD read results. Reflash CrossInk before testing books again.
