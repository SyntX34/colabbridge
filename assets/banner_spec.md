# Branding & Media Specifications

## 1. GitHub Social Preview Banner
- **Dimensions:** `1280 × 640 px` (PNG, < 1 MB)
- **Safe Area:** Keep logo and headline inside the center `1120 × 480 px` box.
- **Layout:** Dark slate background (`#0F172A`), `logo.svg` on the left, **ColabBridge** wordmark + short tagline ("C++20 / C ABI bridge to remote GPU workers") on the right.

## 2. GameBanana Submission Assets
- **Thumbnail:** `530 × 300 px` (16:9 friendly, crisp contrast, minimal text)
- **Screenshot Slots:** `1920 × 1080 px` (16:9 PNG/JPG)
  1. Architecture overview + `logo.svg`
  2. Google Colab worker running with live tunnel URL
  3. C++20 `quickstart` output showing GPU name, VRAM, and task response

## 3. Windows Application Icon (`assets/icon.ico`)
- **Required layers:** `16×16`, `32×32`, `48×48`, and `256×256` PNG-compressed RGBA layers.
- **Source:** Export `assets/logo.svg` at each target size and pack into `assets/icon.ico` (for example with ImageMagick: `magick logo.svg -define icon:auto-resize=256,48,32,16 icon.ico`).
