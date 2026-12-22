// micro:bit hex flasher: pick a .hex from the SD card, press OK, and it is
// copied onto the micro:bit's MICROBIT drive, which programs the micro:bit.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "pico/stdlib.h"
#include "ff.h"
#include "oled.h"
#include "pins.h"
#include "usb_disk.h"

#define MAX_FILES 200
#define NAME_LEN  100
#define LIST_ROWS (OLED_ROWS - 1)   // row 0 is the title bar

static char s_files[MAX_FILES][NAME_LEN];
static int s_nfiles, s_sel, s_top;
static bool s_sd_ok;
static FATFS s_fs_sd, s_fs_usb;
static FIL s_src, s_dst;
static uint8_t s_buf[8192];

// ---------------------------------------------------------------- buttons

typedef enum { BTN_NONE, BTN_UP, BTN_DOWN, BTN_OK, BTN_OK_LONG } btn_t;

#define DEBOUNCE_MS   20
#define REPEAT_DELAY  400
#define REPEAT_EVERY  110
#define LONG_PRESS_MS 1500

static const uint s_btn_pins[3] = { PIN_BTN_UP, PIN_BTN_DOWN, PIN_BTN_OK };
static struct { bool down; uint32_t changed, next_repeat; bool long_fired; } s_btn[3];

static void buttons_init(void) {
    for (int i = 0; i < 3; i++) {
        gpio_init(s_btn_pins[i]);
        gpio_set_dir(s_btn_pins[i], GPIO_IN);
        gpio_pull_up(s_btn_pins[i]);
    }
}

static btn_t buttons_poll(void) {
    uint32_t now = to_ms_since_boot(get_absolute_time());
    for (int i = 0; i < 3; i++) {
        bool raw = !gpio_get(s_btn_pins[i]);
        if (raw != s_btn[i].down && now - s_btn[i].changed >= DEBOUNCE_MS) {
            s_btn[i].down = raw;
            s_btn[i].changed = now;
            if (raw) {
                s_btn[i].next_repeat = now + REPEAT_DELAY;
                s_btn[i].long_fired = false;
                if (i == 0) return BTN_UP;
                if (i == 1) return BTN_DOWN;
            } else if (i == 2 && !s_btn[i].long_fired) {
                return BTN_OK;                      // OK acts on release
            }
        } else if (s_btn[i].down) {
            if (i < 2 && (int32_t)(now - s_btn[i].next_repeat) >= 0) {
                s_btn[i].next_repeat = now + REPEAT_EVERY;
                return i == 0 ? BTN_UP : BTN_DOWN;
            }
            if (i == 2 && !s_btn[i].long_fired && now - s_btn[i].changed >= LONG_PRESS_MS) {
                s_btn[i].long_fired = true;
                return BTN_OK_LONG;
            }
        }
    }
    return BTN_NONE;
}

static void wait_any_button(void) {
    for (;;) {
        usb_disk_task();
        btn_t b = buttons_poll();
        if (b == BTN_UP || b == BTN_DOWN || b == BTN_OK) return;
    }
}

// ---------------------------------------------------------------- screens

static void title(const char *t) {
    oled_fill_row(0, true);
    oled_text(0, 0, t, true);
    oled_text(OLED_COLS - 5, 0, usb_disk_present() ? "MB:OK" : "MB:--", true);
}

static void message(const char *t, const char *l2, const char *l3, const char *l4) {
    oled_clear();
    title(t);
    if (l2) oled_text(0, 2, l2, false);
    if (l3) oled_text(0, 3, l3, false);
    if (l4) oled_text(0, 5, l4, false);
    oled_show();
}

// Name without ".hex", scrolled sideways when it is too long and selected.
static void draw_name(int row, const char *name, bool selected, uint32_t now) {
    char shown[NAME_LEN];
    size_t len = strlen(name) - 4;
    memcpy(shown, name, len);
    shown[len] = 0;
    size_t off = 0;
    if (selected && len > OLED_COLS - 1) {
        size_t span = len - (OLED_COLS - 1);
        size_t step = (now / 300) % (span + 8);      // pause at both ends
        off = step < 4 ? 0 : (step - 4 > span ? span : step - 4);
    }
    if (selected) oled_fill_row(row, true);
    oled_text(1, row, shown + off, selected);
}

static void draw_menu(void) {
    uint32_t now = to_ms_since_boot(get_absolute_time());
    oled_clear();
    char t[24];
    snprintf(t, sizeof t, "HEX %d/%d", s_sel + 1, s_nfiles);
    title(t);
    for (int r = 0; r < LIST_ROWS && s_top + r < s_nfiles; r++)
        draw_name(1 + r, s_files[s_top + r], s_top + r == s_sel, now);
    oled_show();
}

// ---------------------------------------------------------------- SD card

static int cmp_names(const void *a, const void *b) { return strcasecmp(a, b); }

static bool is_hex(const FILINFO *fi) {
    if (fi->fattrib & (AM_DIR | AM_HID | AM_SYS)) return false;
    if (fi->fname[0] == '.') return false;          // macOS "._" files
    size_t n = strlen(fi->fname);
    return n > 4 && n < NAME_LEN && strcasecmp(fi->fname + n - 4, ".hex") == 0;
}

static void scan_sd(void) {
    s_nfiles = s_sel = s_top = 0;
    f_mount(NULL, "0:", 0);
    s_sd_ok = f_mount(&s_fs_sd, "0:", 1) == FR_OK;
    if (!s_sd_ok) { printf("SD: mount failed\n"); return; }
    DIR d;
    static FILINFO fi;
    if (f_opendir(&d, "0:/") != FR_OK) { s_sd_ok = false; return; }
    while (s_nfiles < MAX_FILES && f_readdir(&d, &fi) == FR_OK && fi.fname[0]) {
        if (is_hex(&fi)) strcpy(s_files[s_nfiles++], fi.fname);
    }
    f_closedir(&d);
    qsort(s_files, s_nfiles, NAME_LEN, cmp_names);
    printf("SD: %d hex files\n", s_nfiles);
}

// ---------------------------------------------------------------- flashing

// Waits until cond() is true, keeping USB alive and animating line 5.
static bool wait_for(bool (*cond)(void), uint32_t timeout_ms, const char *what) {
    static const char spin[] = "|/-\\";
    absolute_time_t end = make_timeout_time_ms(timeout_ms);
    uint32_t frame = 0;
    absolute_time_t next = get_absolute_time();
    while (!cond()) {
        usb_disk_task();
        if (time_reached(end)) return false;
        if (time_reached(next)) {
            char l[24];
            snprintf(l, sizeof l, "%s %c", what, spin[frame++ % 4]);
            oled_fill_row(5, false);
            oled_text(0, 5, l, false);
            oled_show();
            next = make_timeout_time_ms(150);
        }
    }
    return true;
}

static uint32_t s_mounts_before, s_unmounts_before;
static bool detached(void) { return usb_disk_unmount_count() != s_unmounts_before; }
static bool reattached(void) { return usb_disk_mount_count() != s_mounts_before && usb_disk_present(); }

static void flash(const char *name) {
    char path[NAME_LEN + 4];
    snprintf(path, sizeof path, "0:/%s", name);
    printf("Flash %s\n", name);

    if (!usb_disk_present()) {
        message("FLASH", "Plug in the", "micro:bit...", "Any button: cancel");
        while (!usb_disk_present()) {
            usb_disk_task();
            btn_t b = buttons_poll();
            if (b == BTN_UP || b == BTN_DOWN || b == BTN_OK) return;
        }
        sleep_ms(300);
    }

    if (f_open(&s_src, path, FA_READ) != FR_OK) {
        message("ERROR", "Can't open file", "on the SD card.", "Any button: back");
        wait_any_button();
        return;
    }
    if (f_mount(&s_fs_usb, "1:", 1) != FR_OK ||
        f_open(&s_dst, "1:/FLASH.HEX", FA_CREATE_ALWAYS | FA_WRITE) != FR_OK) {
        f_close(&s_src);
        f_mount(NULL, "1:", 0);
        message("ERROR", "Can't write to the", "MICROBIT drive.", "Any button: back");
        wait_any_button();
        return;
    }

    s_mounts_before = usb_disk_mount_count();
    s_unmounts_before = usb_disk_unmount_count();
    FSIZE_t total = f_size(&s_src), done = 0;
    bool ok = true;
    int last_pct = -1;
    oled_clear();
    title("FLASHING");
    oled_text(0, 2, name, false);
    while (done < total) {
        UINT br = 0, bw = 0;
        if (f_read(&s_src, s_buf, sizeof s_buf, &br) != FR_OK || br == 0) { ok = false; break; }
        if (f_write(&s_dst, s_buf, br, &bw) != FR_OK || bw != br) { ok = false; break; }
        done += br;
        int pct = (int)(done * 100 / total);
        if (pct != last_pct) {
            char l[24];
            snprintf(l, sizeof l, "Sending %3d%%", pct);
            oled_fill_row(5, false);
            oled_text(0, 5, l, false);
            oled_bar(6, pct);
            oled_show();
            last_pct = pct;
        }
    }
    f_close(&s_dst);   // may fail if the micro:bit already restarted: that is fine
    f_close(&s_src);
    f_mount(NULL, "1:", 0);

    if (!ok) {
        printf("Copy failed at %lu/%lu\n", (unsigned long)done, (unsigned long)total);
        message("ERROR", "Copy stopped.", "Check the cable.", "Any button: back");
        wait_any_button();
        return;
    }

    // The micro:bit programs itself, then disconnects and comes back.
    if (!wait_for(detached, 60000, "Programming") || !wait_for(reattached, 30000, "Restarting")) {
        message("ERROR", "micro:bit did not", "restart. Unplug it", "and try again.");
        wait_any_button();
        return;
    }
    sleep_ms(300);

    // DAPLink leaves FAIL.TXT on the drive when programming failed.
    char reason[64] = "";
    if (f_mount(&s_fs_usb, "1:", 1) == FR_OK && f_open(&s_dst, "1:/FAIL.TXT", FA_READ) == FR_OK) {
        UINT br = 0;
        f_read(&s_dst, reason, sizeof reason - 1, &br);
        reason[br] = 0;
        f_close(&s_dst);
        if (!reason[0]) strcpy(reason, "unknown error");
    }
    f_mount(NULL, "1:", 0);

    if (reason[0]) {
        printf("FAIL.TXT: %s\n", reason);
        for (char *p = reason; *p; p++) if (*p == '\r' || *p == '\n') *p = ' ';
        oled_clear();
        title("FAILED");
        for (int r = 0; r < 3 && strlen(reason) > (size_t)(r * OLED_COLS); r++)
            oled_text(0, 2 + r, reason + r * OLED_COLS, false);
        oled_text(0, 6, "Any button: back", false);
        oled_show();
    } else {
        printf("Done\n");
        message("DONE", "Flashed:", name, "Any button: back");
    }
    wait_any_button();
}

// ---------------------------------------------------------------- main

int main(void) {
    stdio_init_all();
    buttons_init();
    oled_init();
    usb_disk_init();
    printf("micro:bit flasher\n");

    message("HEX FLASHER", "Reading SD card...", NULL, NULL);
    scan_sd();

    absolute_time_t next_draw = get_absolute_time();
    bool last_present = false;
    for (;;) {
        usb_disk_task();
        btn_t b = buttons_poll();

        if (b == BTN_OK_LONG || (b == BTN_OK && s_nfiles == 0)) {
            message("HEX FLASHER", "Reading SD card...", NULL, NULL);
            scan_sd();
            next_draw = get_absolute_time();
            continue;
        }

        if (s_nfiles > 0) {
            if (b == BTN_UP)   s_sel = (s_sel + s_nfiles - 1) % s_nfiles;
            if (b == BTN_DOWN) s_sel = (s_sel + 1) % s_nfiles;
            if (s_sel < s_top) s_top = s_sel;
            if (s_sel >= s_top + LIST_ROWS) s_top = s_sel - LIST_ROWS + 1;
            if (b == BTN_OK) {
                flash(s_files[s_sel]);
                next_draw = get_absolute_time();
                continue;
            }
        }

        bool present = usb_disk_present();
        if (b != BTN_NONE || present != last_present || time_reached(next_draw)) {
            last_present = present;
            if (s_nfiles > 0) draw_menu();
            else if (!s_sd_ok) message("HEX FLASHER", "No SD card found.", "(FAT32 or exFAT)", "OK: try again");
            else message("HEX FLASHER", "No .hex files in", "the SD card's root.", "OK: try again");
            next_draw = make_timeout_time_ms(150);
        }
    }
}
