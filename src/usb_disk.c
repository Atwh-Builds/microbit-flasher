// USB mass-storage host: the micro:bit's MICROBIT drive (DAPLink).
#include "usb_disk.h"
#include "tusb.h"
#include "pico/time.h"

static volatile uint8_t s_addr;          // 0 = no drive
static volatile uint32_t s_mounts, s_unmounts;
static volatile bool s_busy, s_ok;

void usb_disk_init(void) {
    tusb_rhport_init_t init = { .role = TUSB_ROLE_HOST, .speed = TUSB_SPEED_AUTO };
    tusb_init(BOARD_TUH_RHPORT, &init);
}

void usb_disk_task(void) { tuh_task(); }

bool usb_disk_present(void) { return s_addr != 0 && tuh_msc_mounted(s_addr); }
uint32_t usb_disk_mount_count(void) { return s_mounts; }
uint32_t usb_disk_unmount_count(void) { return s_unmounts; }

uint32_t usb_disk_sector_count(void) {
    return s_addr ? tuh_msc_get_block_count(s_addr, 0) : 0;
}

void tuh_msc_mount_cb(uint8_t dev_addr) {
    s_addr = dev_addr;
    s_mounts++;
}

void tuh_msc_umount_cb(uint8_t dev_addr) {
    if (dev_addr == s_addr) s_addr = 0;
    s_busy = false;   // release any waiting transfer
    s_ok = false;
    s_unmounts++;
}

static bool io_done(uint8_t dev_addr, tuh_msc_complete_data_t const *cb) {
    (void)dev_addr;
    s_ok = cb->csw->status == MSC_CSW_STATUS_PASSED;
    s_busy = false;
    return true;
}

static bool wait_io(void) {
    // DAPLink can stall writes while it programs flash, so allow plenty of time
    absolute_time_t end = make_timeout_time_ms(10000);
    while (s_busy) {
        tuh_task();
        if (time_reached(end)) return false;
    }
    return s_ok;
}

// Transfers are split so one command never exceeds 16 KB
#define MAX_BLOCKS 32

bool usb_disk_read(uint8_t *buf, uint32_t sector, uint32_t count) {
    while (count) {
        uint8_t addr = s_addr;
        if (!addr) return false;
        uint16_t n = count > MAX_BLOCKS ? MAX_BLOCKS : (uint16_t)count;
        s_busy = true;
        if (!tuh_msc_read10(addr, 0, buf, sector, n, io_done, 0)) { s_busy = false; return false; }
        if (!wait_io()) return false;
        buf += n * 512; sector += n; count -= n;
    }
    return true;
}

bool usb_disk_write(const uint8_t *buf, uint32_t sector, uint32_t count) {
    while (count) {
        uint8_t addr = s_addr;
        if (!addr) return false;
        uint16_t n = count > MAX_BLOCKS ? MAX_BLOCKS : (uint16_t)count;
        s_busy = true;
        if (!tuh_msc_write10(addr, 0, buf, sector, n, io_done, 0)) { s_busy = false; return false; }
        if (!wait_io()) return false;
        buf += n * 512; sector += n; count -= n;
    }
    return true;
}
