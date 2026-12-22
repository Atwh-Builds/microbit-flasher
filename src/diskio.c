// FatFS glue: drive 0 = SD card, drive 1 = micro:bit (USB).
#include "ff.h"
#include "diskio.h"
#include "sd_spi.h"
#include "usb_disk.h"

#define DRV_SD  0
#define DRV_USB 1

DSTATUS disk_status(BYTE pdrv) {
    if (pdrv == DRV_SD)  return sd_ready() ? 0 : STA_NOINIT;
    if (pdrv == DRV_USB) return usb_disk_present() ? 0 : STA_NODISK;
    return STA_NOINIT;
}

DSTATUS disk_initialize(BYTE pdrv) {
    if (pdrv == DRV_SD)  return sd_init() ? 0 : STA_NOINIT;
    if (pdrv == DRV_USB) return usb_disk_present() ? 0 : STA_NODISK;
    return STA_NOINIT;
}

DRESULT disk_read(BYTE pdrv, BYTE *buff, LBA_t sector, UINT count) {
    bool ok = false;
    if (pdrv == DRV_SD)  ok = sd_read(buff, sector, count);
    if (pdrv == DRV_USB) ok = usb_disk_read(buff, sector, count);
    return ok ? RES_OK : RES_ERROR;
}

DRESULT disk_write(BYTE pdrv, const BYTE *buff, LBA_t sector, UINT count) {
    bool ok = false;
    if (pdrv == DRV_SD)  ok = sd_write(buff, sector, count);
    if (pdrv == DRV_USB) ok = usb_disk_write(buff, sector, count);
    return ok ? RES_OK : RES_ERROR;
}

DRESULT disk_ioctl(BYTE pdrv, BYTE cmd, void *buff) {
    switch (cmd) {
    case CTRL_SYNC:
        return RES_OK;   // all writes are blocking
    case GET_SECTOR_COUNT:
        *(LBA_t *)buff = pdrv == DRV_SD ? sd_sector_count() : usb_disk_sector_count();
        return RES_OK;
    case GET_SECTOR_SIZE:
        *(WORD *)buff = 512;
        return RES_OK;
    case GET_BLOCK_SIZE:
        *(DWORD *)buff = 1;
        return RES_OK;
    }
    return RES_PARERR;
}
