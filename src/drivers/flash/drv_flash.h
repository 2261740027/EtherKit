#ifndef DRV_FLASH_H_
#define DRV_FLASH_H_

#include "drv_status.h"
#include <stdint.h>

/* Blocking and single-caller. Offsets are relative to the chip. Operations
 * initialize on demand. A failed write/erase may have changed part of the range.
 * Erase requires sector alignment; programming cannot change 0 bits to 1. */
drv_status_t drv_flash_init(void);
drv_status_t drv_flash_deinit(void);
drv_status_t drv_flash_read(uint32_t off, void * dst, uint32_t len);
drv_status_t drv_flash_write(uint32_t off, const void * src, uint32_t len);
drv_status_t drv_flash_erase(uint32_t off, uint32_t len);

#endif /* DRV_FLASH_H_ */
