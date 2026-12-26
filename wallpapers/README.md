# GrayReader wallpapers

24 device-ready wallpapers: **680×920 portrait, uncompressed 1-bit BMP**. Six are original procedural illustrations; eighteen were prepared from supplied images. Physical-panel appearance has not yet been verified.

## Install

1. Power off GrayReader before removing its microSD card.
2. Create `/.sleep/` at the **card root**, then copy the desired `.bmp` files from this folder into it. Do not put them in `Books/`, copy this entire repository folder, or delete existing wallpapers unintentionally.
3. Eject the card, reinsert it, and select **Settings → Display → Sleep Screen → Wallpaper → Custom**. Choose **Fit**, then put the reader to sleep.

For example, from the repository root on macOS (replace `YOUR_SD_CARD`):

```sh
mkdir -p "/Volumes/YOUR_SD_CARD/.sleep"
cp -n wallpapers/*.bmp "/Volumes/YOUR_SD_CARD/.sleep/"
```

`cp -n` skips existing filenames. In Finder, **⌘⇧.** reveals hidden folders. No reflash or EPUB optimization is needed. The `/.sleep/` collection takes priority over a root `sleep.bmp`.

## Choose images

- [Supplied-image contact sheet](previews/supplied-images.jpg)
- [Original-illustration contact sheet](previews/original-illustrations.jpg)

The JPEG previews are not device wallpapers. Only copy the `.bmp` files. `manifest.json` records portable filenames, dimensions, processing notes and SHA-256 checksums. Verify the collection with:

```sh
python3 wallpapers/verify.py
```

## Artwork provenance and rights

The six `original-*` wallpapers were drawn procedurally for this project; they are illustrations, not generated photographs. The other eighteen are conversions of user-supplied artwork. Their original licenses/attributions have not been independently verified. Inclusion here does not grant redistribution rights to third-party artwork; do not assume a firmware/code license covers these images.
