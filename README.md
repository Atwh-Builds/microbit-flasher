# micro:bit hex flasher (RP2350)

A handheld "remote" that programs a micro:bit with no computer attached. Put `.hex`
files on a microSD card, choose one on the OLED with the buttons, and press OK. The
Pico 2 acts as a USB host and copies the file onto the micro:bit's `MICROBIT` drive,
the same as dragging and dropping it, and the micro:bit programs itself.

## Hardware (test setup: Cytron Maker Pi Pico)
- Cytron Maker Pi Pico (Rev 1.2) with a Pico 2 (RP2350) or the original Pico (RP2040).
  The SD socket and the three buttons are on the board.
- microSD card, FAT32 or exFAT
- 0.96" SSD1306 128x64 I2C OLED (address 0x3C)
- Micro-USB OTG adapter (micro-B male to USB-A female) + the micro:bit's USB cable
- A 5 V supply (USB power bank or 5 V adapter, 1 A or more)

## Pins

| Part | Signal | GPIO | Where on the Maker Pi Pico |
|---|---|---|---|
| SD card | SCK / MOSI / MISO / CS | GP10 / GP11 / GP12 / GP15 | on-board microSD socket (SPI1) |
| SD card | DAT1 / DAT2 (unused) | GP13 / GP14 | pulled up in firmware |
| OLED | SDA / SCL | GP4 / GP5 | Grove port 3 (I2C0) |
| OLED | VCC / GND | 3V3 / GND | Grove port 3 |
| Button UP / DOWN / OK | | GP20 / GP21 / GP22 | on-board buttons |
| Debug log (optional) | UART TX / RX | GP0 / GP1 | Grove port 1, 115200 baud |
| 5 V in | + / − | VBUS / GND | VBUS pin on the header |
| micro:bit | USB | — | Pico's micro-USB port, via OTG adapter |

With a standard Grove cable on port 3: white = SDA (GP4), yellow = SCL (GP5),
red = 3V3, black = GND. Avoid GP18/GP19 (buzzer and audio) and GP28 (RGB LED).
Pin numbers are in [src/pins.h](src/pins.h).

**Power:** feed 5 V into **VBUS**. The Pico's micro-USB connector shares that rail,
so the 5 V also powers the micro:bit through the OTG adapter. Disconnect this
supply whenever you plug the Pico into a computer.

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

Add `-DPICO_BOARD=pico` for the original Pico (RP2040); the default is `pico2`.

Ready-built files are in [dist/](dist/): `microbit_flasher_pico2.uf2` (RP2350) and
`microbit_flasher_pico.uf2` (RP2040). To install, hold **BOOTSEL**, plug the Pico
into a computer, and copy the file onto the `RP2350` or `RPI-RP2` drive.

## Notes
- FatFS R0.15 (in `lib/fatfs`, configured for 2 volumes + exFAT) by ChaN, BSD-style license.
- The micro:bit's interface chip (DAPLink) accepts any filename ending in `.hex`;
  the firmware always writes `FLASH.HEX`.
