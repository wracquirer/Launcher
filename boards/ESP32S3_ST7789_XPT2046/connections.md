
# ESP32-S3 N16R8 Custom Launcher Board

## Main Hardware

- MCU: ESP32-S3
- Flash: 16MB
- PSRAM: 8MB OPI
- Display: 2.8-inch ST7789
- Resolution: 240x320
- Touch: XPT2046 resistive touchscreen
- Storage: SPI microSD card

## Display and Shared SPI Bus

| Signal | GPIO |
|---|---:|
| TFT SCK | 12 |
| TFT MOSI | 11 |
| TFT MISO | 13 |
| TFT CS | 14 |
| TFT DC | 8 |
| TFT RST | 6 |
| TFT Backlight | 15 |

## XPT2046 Touch

| Signal | GPIO |
|---|---:|
| Touch SCK | 12 |
| Touch MOSI | 11 |
| Touch MISO | 13 |
| Touch CS | 10 |
| Touch IRQ | 5 |

Touch and TFT share the same SPI bus.

## MicroSD Card

| Signal | GPIO |
|---|---:|
| SD SCK | 12 |
| SD MOSI | 11 |
| SD MISO | 13 |
| SD CS | 9 |

The SD card shares the SPI bus with the display and touch controller.

## SPI Chip Select Summary

| Device | CS GPIO |
|---|---:|
| ST7789 Display | 14 |
| XPT2046 Touch | 10 |
| microSD Card | 9 |

All SPI chip-select pins must remain HIGH when their
respective devices are not being accessed.

## Display Settings

- Driver: ST7789
- Width: 240
- Height: 320
- Rotation: 1
- Display bus: Hardware SPI
- Initial IPS setting: 1
- Display offsets: 0, 0, 0, 0

## Power

- ESP32-S3 operating voltage: 3.3V logic
- TFT module power: according to module specification
- Never connect 5V signals directly to ESP32 GPIO.
