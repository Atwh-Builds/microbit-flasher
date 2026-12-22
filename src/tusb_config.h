#pragma once

#define CFG_TUSB_OS                 OPT_OS_PICO
#define CFG_TUSB_DEBUG              0

// Native USB port (roothub port 0) runs as host
#define CFG_TUH_ENABLED             1
#define BOARD_TUH_RHPORT            0
#define CFG_TUSB_RHPORT0_MODE       OPT_MODE_HOST
#define CFG_TUH_MEM_ALIGN           __attribute__((aligned(4)))

// The micro:bit is a composite device (MSC + CDC + HID); only its MSC part is used
#define CFG_TUH_ENUMERATION_BUFSIZE 512
#define CFG_TUH_HUB                 0
#define CFG_TUH_DEVICE_MAX          1
#define CFG_TUH_MSC                 1
#define CFG_TUH_MSC_MAXLUN          1
#define CFG_TUH_CDC                 0
#define CFG_TUH_HID                 0
#define CFG_TUH_VENDOR              0
