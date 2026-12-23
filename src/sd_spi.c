// Minimal SD card driver over SPI (SDSC v1/v2 and SDHC/SDXC).
#include "sd_spi.h"
#include "pins.h"
#include "hardware/gpio.h"
#include "hardware/spi.h"
#include "pico/time.h"

#define CMD0   0
#define CMD8   8
#define CMD9   9
#define CMD12  12
#define CMD16  16
#define CMD17  17
#define CMD24  24
#define CMD55  55
#define CMD58  58
#define ACMD41 41

static bool s_ready;
static bool s_block_addr;   // SDHC/SDXC use block addresses, SDSC byte addresses
static uint32_t s_sectors;

static uint8_t xfer(uint8_t b) {
    uint8_t r;
    spi_write_read_blocking(SD_SPI, &b, &r, 1);
    return r;
}

static void cs_high(void) { gpio_put(PIN_SD_CS, 1); xfer(0xFF); }
static void cs_low(void)  { gpio_put(PIN_SD_CS, 0); }

static bool wait_ready(uint32_t ms) {
    absolute_time_t end = make_timeout_time_ms(ms);
    do {
        if (xfer(0xFF) == 0xFF) return true;
    } while (!time_reached(end));
    return false;
}

// Sends a command with CS left low; caller must call cs_high() when done.
static uint8_t send_cmd(uint8_t cmd, uint32_t arg) {
    if (cmd == ACMD41) {
        uint8_t r = send_cmd(CMD55, 0);
        cs_high();
        if (r > 1) return r;
        cmd = 41;
    }
    cs_low();
    if (cmd != CMD0 && !wait_ready(500)) return 0xFF;
    uint8_t crc = 0x01;
    if (cmd == CMD0) crc = 0x95;
    if (cmd == CMD8) crc = 0x87;
    uint8_t frame[6] = { (uint8_t)(0x40 | cmd), (uint8_t)(arg >> 24), (uint8_t)(arg >> 16),
                         (uint8_t)(arg >> 8), (uint8_t)arg, crc };
    spi_write_blocking(SD_SPI, frame, 6);
    if (cmd == CMD12) xfer(0xFF);
    uint8_t r;
    int n = 10;
    do { r = xfer(0xFF); } while ((r & 0x80) && --n);
    return r;
}

static bool read_data(uint8_t *buf, uint32_t len) {
    absolute_time_t end = make_timeout_time_ms(200);
    uint8_t token;
    do { token = xfer(0xFF); } while (token == 0xFF && !time_reached(end));
    if (token != 0xFE) return false;
    spi_read_blocking(SD_SPI, 0xFF, buf, len);
    xfer(0xFF); xfer(0xFF);   // CRC
    return true;
}

static uint32_t csd_sectors(const uint8_t *csd) {
    if ((csd[0] >> 6) == 1) {                     // CSD v2 (SDHC/SDXC)
        uint32_t c_size = ((uint32_t)(csd[7] & 0x3F) << 16) | ((uint32_t)csd[8] << 8) | csd[9];
        return (c_size + 1) * 1024;
    }
    // CSD v1 (SDSC)
    uint32_t read_bl_len = csd[5] & 0x0F;
    uint32_t c_size = ((uint32_t)(csd[6] & 0x03) << 10) | ((uint32_t)csd[7] << 2) | (csd[8] >> 6);
    uint32_t mult = ((csd[9] & 0x03) << 1) | (csd[10] >> 7);
    return (c_size + 1) << (mult + 2 + read_bl_len - 9);
}

bool sd_init(void) {
    s_ready = false;
    spi_init(SD_SPI, 400 * 1000);
    gpio_set_function(PIN_SD_SCK, GPIO_FUNC_SPI);
    gpio_set_function(PIN_SD_MOSI, GPIO_FUNC_SPI);
    gpio_set_function(PIN_SD_MISO, GPIO_FUNC_SPI);
    gpio_pull_up(PIN_SD_MISO);
#ifdef PIN_SD_DAT1
    gpio_init(PIN_SD_DAT1); gpio_pull_up(PIN_SD_DAT1);
    gpio_init(PIN_SD_DAT2); gpio_pull_up(PIN_SD_DAT2);
#endif
    gpio_init(PIN_SD_CS);
    gpio_set_dir(PIN_SD_CS, GPIO_OUT);
    gpio_put(PIN_SD_CS, 1);

    sleep_ms(2);
    for (int i = 0; i < 10; i++) xfer(0xFF);      // 80 clocks with CS high

    uint8_t r = 0xFF;
    for (int i = 0; i < 20 && r != 0x01; i++) { r = send_cmd(CMD0, 0); cs_high(); }
    if (r != 0x01) return false;

    bool v2 = false;
    r = send_cmd(CMD8, 0x1AA);
    if (r == 0x01) {
        uint8_t ocr[4];
        spi_read_blocking(SD_SPI, 0xFF, ocr, 4);
        if (ocr[2] != 0x01 || ocr[3] != 0xAA) { cs_high(); return false; }
        v2 = true;
    }
    cs_high();

    absolute_time_t end = make_timeout_time_ms(1500);
    do { r = send_cmd(ACMD41, v2 ? 0x40000000 : 0); cs_high(); }
    while (r != 0x00 && !time_reached(end));
    if (r != 0x00) return false;

    s_block_addr = false;
    if (v2) {
        if (send_cmd(CMD58, 0) != 0x00) { cs_high(); return false; }
        uint8_t ocr[4];
        spi_read_blocking(SD_SPI, 0xFF, ocr, 4);
        s_block_addr = (ocr[0] & 0x40) != 0;
        cs_high();
    }
    if (!s_block_addr) { send_cmd(CMD16, 512); cs_high(); }

    uint8_t csd[16];
    if (send_cmd(CMD9, 0) != 0x00 || !read_data(csd, 16)) { cs_high(); return false; }
    cs_high();
    s_sectors = csd_sectors(csd);

    spi_set_baudrate(SD_SPI, 20 * 1000 * 1000);
    s_ready = true;
    return true;
}

bool sd_ready(void) { return s_ready; }
uint32_t sd_sector_count(void) { return s_sectors; }

bool sd_read(uint8_t *buf, uint32_t sector, uint32_t count) {
    if (!s_ready) return false;
    for (uint32_t i = 0; i < count; i++, buf += 512) {
        uint32_t addr = s_block_addr ? sector + i : (sector + i) * 512;
        bool ok = send_cmd(CMD17, addr) == 0x00 && read_data(buf, 512);
        cs_high();
        if (!ok) return false;
    }
    return true;
}

bool sd_write(const uint8_t *buf, uint32_t sector, uint32_t count) {
    if (!s_ready) return false;
    for (uint32_t i = 0; i < count; i++, buf += 512) {
        uint32_t addr = s_block_addr ? sector + i : (sector + i) * 512;
        if (send_cmd(CMD24, addr) != 0x00) { cs_high(); return false; }
        xfer(0xFF);
        xfer(0xFE);
        spi_write_blocking(SD_SPI, buf, 512);
        xfer(0xFF); xfer(0xFF);                   // dummy CRC
        bool ok = (xfer(0xFF) & 0x1F) == 0x05 && wait_ready(500);
        cs_high();
        if (!ok) return false;
    }
    return true;
}
