#pragma once
#include <stdbool.h>
#include <stdint.h>

bool sd_init(void);                       // true when a card answered and is ready
bool sd_ready(void);
uint32_t sd_sector_count(void);
bool sd_read(uint8_t *buf, uint32_t sector, uint32_t count);
bool sd_write(const uint8_t *buf, uint32_t sector, uint32_t count);
