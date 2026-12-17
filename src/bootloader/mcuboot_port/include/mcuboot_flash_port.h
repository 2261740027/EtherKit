#ifndef MCUBOOT_FLASH_PORT_H_
#define MCUBOOT_FLASH_PORT_H_

/* Blocking, single-caller access through flash_map_backend/flash_map_backend.h.
 * Writes require erased bits (NOR cannot program 0 to 1); erase offsets/lengths
 * must be sector aligned. The bootloader partition is read-only.
 * All operations return 0 on success, -1 on failure; a failed write/erase may
 * have modified part of the requested range. Callers must serialize access.
 */
int mcuboot_flash_init(void);
/* Wait for pending operations before closing an instance owned by this port.
 * If the device stays busy or close fails, retain it for a later retry. */
void mcuboot_flash_deinit(void);

#endif /* MCUBOOT_FLASH_PORT_H_ */
