// SSD1306 128x64 over I2C, text only.
#include "oled.h"
#include "font5x7.h"
#include "pins.h"
#include <string.h>
#include "hardware/gpio.h"
#include "hardware/i2c.h"

static uint8_t s_buf[1 + OLED_W * OLED_H / 8];   // [0] = data control byte
#define FB (s_buf + 1)

static bool cmds(const uint8_t *c, size_t n) {
    uint8_t pkt[2] = { 0x00, 0 };
    for (size_t i = 0; i < n; i++) {
        pkt[1] = c[i];
        if (i2c_write_blocking(OLED_I2C, OLED_ADDR, pkt, 2, false) != 2) return false;
    }
    return true;
}

bool oled_init(void) {
    i2c_init(OLED_I2C, 400 * 1000);
    gpio_set_function(PIN_OLED_SDA, GPIO_FUNC_I2C);
    gpio_set_function(PIN_OLED_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(PIN_OLED_SDA);
    gpio_pull_up(PIN_OLED_SCL);
    static const uint8_t init[] = {
        0xAE,             // display off
        0xD5, 0x80,       // clock
        0xA8, 0x3F,       // multiplex 64
        0xD3, 0x00,       // offset
        0x40,             // start line 0
        0x8D, 0x14,       // charge pump on
        0x20, 0x00,       // horizontal addressing
        0xA1,             // segment remap
        0xC8,             // COM scan descending
        0xDA, 0x12,       // COM pins
        0x81, 0xCF,       // contrast
        0xD9, 0xF1,       // precharge
        0xDB, 0x40,       // VCOMH
        0xA4, 0xA6,       // follow RAM, normal
        0xAF,             // display on
    };
    oled_clear();
    if (!cmds(init, sizeof init)) return false;
    oled_show();
    return true;
}

void oled_clear(void) { memset(FB, 0, OLED_W * OLED_H / 8); }

void oled_fill_row(int row, bool on) {
    if (row < 0 || row >= OLED_ROWS) return;
    memset(FB + row * OLED_W, on ? 0xFF : 0x00, OLED_W);
}

void oled_text(int col, int row, const char *s, bool inverted) {
    if (row < 0 || row >= OLED_ROWS) return;
    uint8_t *line = FB + row * OLED_W;
    for (int x = col * 6; *s && x + 6 <= OLED_W; s++, x += 6) {
        char c = *s;
        if (c < 32 || c > 126) c = '?';
        const uint8_t *g = font5x7[c - 32];
        for (int i = 0; i < 5; i++) line[x + i] = inverted ? (uint8_t)~g[i] : g[i];
        line[x + 5] = inverted ? 0xFF : 0x00;
    }
}

void oled_bar(int row, int percent) {
    if (row < 0 || row >= OLED_ROWS) return;
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;
    uint8_t *line = FB + row * OLED_W;
    int fill = 2 + (OLED_W - 4) * percent / 100;
    for (int x = 0; x < OLED_W; x++) {
        if (x == 0 || x == OLED_W - 1) line[x] = 0x7E;      // ends
        else if (x < fill)             line[x] = 0x7E;      // filled
        else                           line[x] = 0x42;      // outline
    }
}

void oled_show(void) {
    static const uint8_t win[] = { 0x21, 0, OLED_W - 1, 0x22, 0, OLED_ROWS - 1 };
    cmds(win, sizeof win);
    s_buf[0] = 0x40;
    i2c_write_blocking(OLED_I2C, OLED_ADDR, s_buf, sizeof s_buf, false);
}
