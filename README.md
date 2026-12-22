# micro:bit hex flasher (RP2350)

A handheld "remote" that programs a micro:bit with no computer attached. Put `.hex`
files on a microSD card, choose one on the OLED with the buttons, and press OK. The
Pico 2 acts as a USB host and copies the file onto the micro:bit's `MICROBIT` drive,
the same as dragging and dropping it, and the micro:bit programs itself.

## Parts
- Raspberry Pi Pico 2 (RP2350)
- microSD card SPI module (3.3 V), FAT32 or exFAT card
- 0.96" SSD1306 128x64 I2C OLED (address 0x3C)
- 3 push buttons
- Micro-USB OTG adapter (micro-B male to USB-A female) + the micro:bit's normal USB cable
- A 5 V supply (USB power bank or 5 V adapter, 1 A or more)

## Wiring (Pico 2)

| Part | Signal | GPIO | Pico pin |
|---|---|---|---|
| SD card | MISO (DO) | GP16 | 21 |
| SD card | CS | GP17 | 22 |
| SD card | SCK (CLK) | GP18 | 24 |
| SD card | MOSI (DI) | GP19 | 25 |
| SD card | VCC / GND | 3V3(OUT) / GND | 36 / 23 |
| OLED | SDA | GP4 | 6 |
| OLED | SCL | GP5 | 7 |
| OLED | VCC / GND | 3V3(OUT) / GND | 36 / 8 |
| Button UP | to GND | GP10 | 14 |
| Button DOWN | to GND | GP11 | 15 |
| Button OK | to GND | GP12 | 16 |
| Debug log (optional) | UART TX / RX | GP0 / GP1 | 1 / 2 |
| 5 V in | + / − | VBUS / GND | 40 / 38 |
| micro:bit | USB | native micro-USB port, via OTG adapter | — |

The buttons need no resistors: internal pull-ups are used. Pin numbers are in
[src/pins.h](src/pins.h).

**Power:** feed 5 V into **VBUS (pin 40)**. The Pico's micro-USB connector shares
that rail, so the 5 V also powers the micro:bit through the OTG adapter. Disconnect
this 5 V supply whenever you plug the Pico into a computer.

## Using it
- Copy `.hex` files to the **root** of the SD card. Long names scroll on the screen.
- **UP / DOWN** choose a file (hold to scroll). **OK** flashes it.
- **Hold OK for 1.5 s** to re-read the SD card after you change it.
- `MB:OK` in the title bar means the micro:bit is connected.
- After flashing, it waits for the micro:bit to restart and checks for `FAIL.TXT`.
  If that file is there, the error is shown on the screen.

## Build
Needs `cmake`, `gcc-arm-none-eabi` and the [Pico SDK](https://github.com/raspberrypi/pico-sdk)
with its `lib/tinyusb` submodule.

```sh
export PICO_SDK_PATH=~/pico-sdk
cmake -S . -B build
cmake --build build -j4
```

To install: hold **BOOTSEL** on the Pico 2, plug it into a computer, and copy
`build/microbit_flasher.uf2` onto the `RP2350` drive.

## Notes
- FatFS R0.15 (in `lib/fatfs`, configured for 2 volumes + exFAT) by ChaN, BSD-style license.
- The micro:bit's interface chip (DAPLink) accepts any filename ending in `.hex`;
  the firmware always writes `FLASH.HEX`.
