# GrayReader

Custom DIY e-reader hand soldered with a Seeed Studio XIAO ESP32-S3 Plus, Good Display GDEH0576T81 (5.76", DESPI-C02), SPI SD card reader, and a 6-button array. See [wiring.md](wiring.md) for the pinout.

## Photos

| Sleep screen | Reading view |
| --- | --- |
| [![GrayReader displaying a sailing ship sleep wallpaper](gallery/IMG_6276.jpeg)](gallery/IMG_6276.jpeg) | [![GrayReader displaying a book page](gallery/IMG_6280.jpeg)](gallery/IMG_6280.jpeg) |

[View the full photo gallery](gallery/README.md)
[Checkout a quick demo](https://www.youtube.com/watch?v=Eh0oTYjTuA0)
[Hackster build guide](https://www.hackster.io/varahan/grayreader-homemade-eink-book-reader-9d3e7f)

## CrossInk firmware

Crossink (powered by freeink) is currently used, though we can use anything else too. With the submodules initialized and PlatformIO installed, run from this directory:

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

We made the following changes to firmware
* FreeInk SDK - https://github.com/Free-Ink/freeink-sdk/pull/327
* CrossInk - https://github.com/uxjulia/CrossInk/compare/main...haricane8133:CrossInk:grayreader

### Transfer and read a book

- **microSD (simplest):** Power off the reader, copy an `.epub` or `.txt` file to the SD card, eject the card, then reinsert it before booting.
- **Wi-Fi (leave the card in):** On the reader select **Home → File Transfer → Join a Network** and join a 2.4 GHz network. Open the URL shown on the reader from a computer on that network. In **File Manager**, open the destination folder and drag in the book. Alternatively, select **Create Hotspot**, join `CrossPoint-Reader`, and open the displayed URL (typically `http://192.168.4.1/`). Exit File Transfer when done. GrayReader does not expose its microSD as a USB Drive.

### Sleep-screen wallpapers

The [wallpapers folder](wallpapers/) contains 60 device-ready **680×920, 1-bit BMPs**. The six files ending in `-ink.bmp` are higher-contrast versions of the matching wallpapers.

1. Power off the reader before removing its microSD card.
2. Copy the BMP files directly into `/.sleep/` at the card root. For example, use `/.sleep/26-coffee-in-bed.bmp`. CrossInk checks the visible `/sleep/` folder only if `/.sleep/` is absent. It does not search subfolders.
3. Eject and reinsert the card. Select **Settings → Display → Sleep Screen → Wallpaper → Custom** and leave **Cover Mode** on **Fit**. A fresh card defaults to **Dark** because CrossInk stores the settings in `/.crosspoint/`.
4. In **Browse Files**, hold B1 for one second to show hidden folders. Tap B2 to open `.sleep` and preview a BMP. Return home and hold B2 to test sleep.

CrossInk shuffles the images automatically in **Custom** mode unless a specific file is pinned. A previously selected sleep folder takes precedence over the default folders while it exists. With GrayReader’s default controls, holding B2 triggers sleep, so the default folder works without a long press on a folder.

On macOS, **⌘⇧.** shows hidden folders such as `.sleep`. No firmware reflash is needed.

## License

GrayReader’s original code and documentation are licensed under the [MIT License](LICENSE). The CrossInk firmware submodule retains its own license and copyright notices.
