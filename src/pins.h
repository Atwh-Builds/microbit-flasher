// Pin map for a Raspberry Pi Pico 2 (RP2350). Change here if you wire differently.
#pragma once

// microSD card module (SPI0)
#define SD_SPI          spi0
#define PIN_SD_MISO     16   // Pico pin 21
#define PIN_SD_CS       17   // Pico pin 22
#define PIN_SD_SCK      18   // Pico pin 24
#define PIN_SD_MOSI     19   // Pico pin 25

// SSD1306 128x64 OLED (I2C0)
#define OLED_I2C        i2c0
#define OLED_ADDR       0x3C
#define PIN_OLED_SDA    4    // Pico pin 6
#define PIN_OLED_SCL    5    // Pico pin 7

// Buttons: each from the GPIO to GND (internal pull-ups are used)
#define PIN_BTN_UP      10   // Pico pin 14
#define PIN_BTN_DOWN    11   // Pico pin 15
#define PIN_BTN_OK      12   // Pico pin 16

// Debug log: UART0 TX on GP0 (pin 1), RX on GP1 (pin 2), 115200 baud
// micro:bit: native micro-USB port, in USB host mode, through an OTG adapter
