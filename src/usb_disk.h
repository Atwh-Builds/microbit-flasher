#pragma once
#include <stdbool.h>
#include <stdint.h>

void usb_disk_init(void);
void usb_disk_task(void);              // call often; runs the USB host stack
bool usb_disk_present(void);           // micro:bit's MICROBIT drive is attached
uint32_t usb_disk_mount_count(void);   // increments each time a drive attaches
uint32_t usb_disk_unmount_count(void); // increments each time it detaches
uint32_t usb_disk_sector_count(void);
bool usb_disk_read(uint8_t *buf, uint32_t sector, uint32_t count);
bool usb_disk_write(const uint8_t *buf, uint32_t sector, uint32_t count);
