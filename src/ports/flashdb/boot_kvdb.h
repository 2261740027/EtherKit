#ifndef BOOT_KVDB_H_
#define BOOT_KVDB_H_

#include "drv_status.h"
#include <stddef.h>

/* Single foreground caller. Initialize in the boot manager only.
 * Reads require the exact stored length. DRV_ERR means no matching record.
 * Only consume the destination on DRV_OK. */
drv_status_t boot_kvdb_init(void);
drv_status_t boot_kvdb_read(const char * key, void * data, size_t size);
drv_status_t boot_kvdb_write(const char * key, const void * data, size_t size);
drv_status_t boot_kvdb_delete(const char * key);

#endif
