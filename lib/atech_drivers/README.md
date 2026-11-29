# Atech module drivers (vendored)

Unmodified driver sources for the Atech 14-port ESP32-S3 motherboard modules, copied from the
**Atech Python SDK** (`pip install atech`, version 1.0.0a12, MIT licence, https://atech.dev/docs).

| File | Module |
| :--- | :--- |
| `st7735_tft.*` | 160x80 colour display (double-width, SPI) |
| `button.*`, `atech_gestures.*`, `atech_tap_classifier.h` | button with tap / double / triple / long-press + V2.0 RGB light |
| `neopixel.*` | 3x3 LED grid (RGB on Line A, RGBW on Line B) |
| `icm40608.*`, `i2c_*` | orientation sensor (ICM-40608 or LSM6DSOX, bit-banged I2C) |
| `atech_spi_hosts.h`, `atech_soft_spi.h` | SPI host bookkeeping used by the display driver |

Used only by `src/controller_atech/` (`pio run -e controller_atech`). To update, copy the same files
from a newer SDK's `atech/catalog/data/{modules,shared,drivers}`.
