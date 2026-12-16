#ifndef MCUBOOT_CONFIG_H_
#define MCUBOOT_CONFIG_H_

/* Single image configuration (Primary + Secondary slots) */
#define MCUBOOT_IMAGE_NUMBER                    1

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
#define MCUBOOT_MAX_IMG_SECTORS                 384
#define MCUBOOT_USE_FLASH_AREA_GET_SECTORS      1

/* Disable watchdog / logging hooks for initial minimal compilation */
#define MCUBOOT_WATCHDOG_FEED()                 do { } while (0)

#endif /* MCUBOOT_CONFIG_H_ */
