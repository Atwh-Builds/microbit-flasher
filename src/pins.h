// Pin map for a Cytron Maker Pi Pico (Rev 1.2) with a Pico 2 (RP2350) or Pico (RP2040).
// Change here if you wire differently.
#pragma once

// On-board microSD socket (SPI1). GP13/GP14 (DAT1/DAT2) are unused but need pull-ups.
#define SD_SPI          spi1
#define PIN_SD_SCK      10
#define PIN_SD_MOSI     11   // SD "SDI" / CMD
#define PIN_SD_MISO     12   // SD "SDO" / DAT0
#define PIN_SD_DAT1     13
#define PIN_SD_DAT2     14
#define PIN_SD_CS       15   // CD/DAT3

// SSD1306 128x64 OLED (I2C0) on Grove port 3
#define OLED_I2C        i2c0
#define OLED_ADDR       0x3C
#define PIN_OLED_SDA    4
#define PIN_OLED_SCL    5

// On-board programmable buttons (to GND, pulled up on the board)
#define PIN_BTN_UP      20
#define PIN_BTN_DOWN    21
#define PIN_BTN_OK      22

// Debug log: UART0 TX on GP0, RX on GP1 (Grove port 1), 115200 baud
// micro:bit: the Pico's micro-USB port, in USB host mode, through an OTG adapter
