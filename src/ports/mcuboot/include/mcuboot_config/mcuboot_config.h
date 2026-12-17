#ifndef MCUBOOT_CONFIG_H_
#define MCUBOOT_CONFIG_H_

#include "flash_layout.h"
#include "board_config.h"

/* Single image configuration (Primary + Secondary slots) */
#define MCUBOOT_IMAGE_NUMBER                    1
#define MCUBOOT_FIH_PROFILE_OFF                 1

/* Validate primary slot on boot using SHA-256 (TinyCrypt) */
#define MCUBOOT_VALIDATE_PRIMARY_SLOT           1
#define MCUBOOT_USE_TINYCRYPT                   1

/* Upgrade strategy: RAM Load with automatic revert on unconfirmed boot.
 * App image is loaded from Flash Slot A/B directly into RZ/N2L System RAM
 * (0x10000000, 1.5MB), which does not overlap Bootloader running in ATCM/BTCM. */
#define MCUBOOT_RAM_LOAD                        1
#define MCUBOOT_RAM_LOAD_REVERT                 1
#define IMAGE_EXECUTABLE_RAM_START              (0x10000000U)
#define IMAGE_EXECUTABLE_RAM_SIZE               (0x00180000U) /* 1.5 MB System RAM */

/* GD25LQ64E: 8MB total, 4KB uniform sector size.
 * 384 sectors * 4KB = 1.5MB per image slot (Slot A / Slot B). */
#define MCUBOOT_MAX_IMG_SECTORS                 (FLASH_SLOT_SIZE / FLASH_SECTOR_SIZE)
#define MCUBOOT_USE_FLASH_AREA_GET_SECTORS      1

/* MCUmgr / SMP serial recovery over UART0 */
#define MCUBOOT_SERIAL_MAX_RECEIVE_SIZE         1024
#define MCUBOOT_SERIAL_IMG_GRP_HASH             1
#define MCUBOOT_SERIAL_IMG_GRP_IMAGE_STATE      1
#define MCUBOOT_PERUSER_MGMT_GROUP_ENABLED      0

/* Watchdog / CPU idle hooks */
#define MCUBOOT_WATCHDOG_FEED()                 BOARD_WATCHDOG_FEED()
#define MCUBOOT_CPU_IDLE()                      do { __asm volatile ("wfi"); } while (0)

#endif /* MCUBOOT_CONFIG_H_ */
