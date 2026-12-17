#ifndef ETHERKIT_FAL_CFG_H_
#define ETHERKIT_FAL_CFG_H_

#include "flash_layout.h"

#define FAL_PRINTF(...) ((void) 0)
#define FAL_QSPI_NAME "gd25lq64e"
#define FAL_BOOT_KVDB_NAME "boot_kvdb"

extern const struct fal_flash_dev g_boot_flash;
#define FAL_FLASH_DEV_TABLE { &g_boot_flash }
#define FAL_PART_HAS_TABLE_CFG
#define FAL_PART_TABLE \
    { { FAL_PART_MAGIC_WORD, FAL_BOOT_KVDB_NAME, FAL_QSPI_NAME, \
        FLASH_BOOT_KVDB_OFFSET, FLASH_BOOT_KVDB_SIZE, 0U } }

#endif
