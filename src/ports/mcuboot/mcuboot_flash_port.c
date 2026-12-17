#include "flash_map_backend/flash_map_backend.h"
#include "sysflash/sysflash.h"
#include "mcuboot_flash_port.h"
#include "drv_flash.h"
#include "flash_layout.h"

#include <stdbool.h>

static const struct flash_area g_flash_areas[] =
{
    {
        .fa_id        = FLASH_AREA_BOOTLOADER,
        .fa_device_id = FLASH_DEVICE_QSPI_FLASH,
        .pad16        = 0,
        .fa_off       = FLASH_AREA_BOOTLOADER_OFFSET,
        .fa_size      = FLASH_AREA_BOOTLOADER_SIZE,
    },
    {
        .fa_id        = FLASH_AREA_IMAGE_0_PRIMARY,
        .fa_device_id = FLASH_DEVICE_QSPI_FLASH,
        .pad16        = 0,
        .fa_off       = FLASH_AREA_IMAGE_0_PRIMARY_OFF,
        .fa_size      = FLASH_AREA_IMAGE_0_PRIMARY_SIZE,
    },
    {
        .fa_id        = FLASH_AREA_IMAGE_0_SECONDARY,
        .fa_device_id = FLASH_DEVICE_QSPI_FLASH,
        .pad16        = 0,
        .fa_off       = FLASH_AREA_IMAGE_0_SECONDARY_OFF,
        .fa_size      = FLASH_AREA_IMAGE_0_SECONDARY_SIZE,
    },
    {
        .fa_id        = FLASH_AREA_APP_STORAGE,
        .fa_device_id = FLASH_DEVICE_QSPI_FLASH,
        .pad16        = 0,
        .fa_off       = FLASH_AREA_APP_STORAGE_OFFSET,
        .fa_size      = FLASH_AREA_APP_STORAGE_SIZE,
    },
};

static bool flash_range_valid(const struct flash_area * fa, uint32_t off, uint32_t len)
{
    if ((NULL == fa) || (FLASH_DEVICE_QSPI_FLASH != fa->fa_device_id))
    {
        return false;
    }

    /* Even a malformed area descriptor must not reach Boot KVDB. */
    if ((fa->fa_off > FLASH_BOOT_KVDB_OFFSET) ||
        (fa->fa_size > (FLASH_BOOT_KVDB_OFFSET - fa->fa_off)))
    {
        return false;
    }

    if ((off > fa->fa_size) || (len > (fa->fa_size - off)))
    {
        return false;
    }

    return true;
}

int mcuboot_flash_init(void)
{
    return (DRV_OK == drv_flash_init()) ? 0 : -1;
}

void mcuboot_flash_deinit(void)
{
    (void) drv_flash_deinit();
}

int flash_area_open(uint8_t id, const struct flash_area ** area_outp)
{
    if (NULL == area_outp)
    {
        return -1;
    }

    *area_outp = NULL;

    for (size_t i = 0U; i < (sizeof(g_flash_areas) / sizeof(g_flash_areas[0])); i++)
    {
        if (g_flash_areas[i].fa_id == id)
        {
            if (0 != mcuboot_flash_init())
            {
                return -1;
            }

            *area_outp = &g_flash_areas[i];
            return 0;
        }
    }

    return -1;
}

void flash_area_close(const struct flash_area * fa)
{
    (void) fa;
}

int flash_area_read(const struct flash_area * fa, uint32_t off, void * dst, uint32_t len)
{
    if (!flash_range_valid(fa, off, len))
    {
        return -1;
    }
    return (DRV_OK == drv_flash_read(fa->fa_off + off, dst, len)) ? 0 : -1;
}

int flash_area_write(const struct flash_area * fa, uint32_t off, const void * src, uint32_t len)
{
    if (!flash_range_valid(fa, off, len) || (FLASH_AREA_BOOTLOADER == fa->fa_id))
    {
        return -1;
    }
    return (DRV_OK == drv_flash_write(fa->fa_off + off, src, len)) ? 0 : -1;
}

int flash_area_erase(const struct flash_area * fa, uint32_t off, uint32_t len)
{
    if (!flash_range_valid(fa, off, len) || (FLASH_AREA_BOOTLOADER == fa->fa_id))
    {
        return -1;
    }
    return (DRV_OK == drv_flash_erase(fa->fa_off + off, len)) ? 0 : -1;
}

uint32_t flash_area_align(const struct flash_area * area)
{
    (void) area;
    return FLASH_WRITE_ALIGN;
}

uint8_t flash_area_erased_val(const struct flash_area * area)
{
    (void) area;
    return FLASH_ERASED_VALUE;
}

int flash_area_get_sectors(int fa_id, uint32_t * count, struct flash_sector * sectors)
{
    const struct flash_area * fa = NULL;

    if ((NULL == count) || (NULL == sectors) || (fa_id < 0) || (fa_id > UINT8_MAX) ||
        (0 != flash_area_open((uint8_t) fa_id, &fa)))
    {
        return -1;
    }

    uint32_t num_sectors = fa->fa_size / FLASH_SECTOR_SIZE;
    if (num_sectors > *count)
    {
        return -1;
    }

    for (uint32_t i = 0U; i < num_sectors; i++)
    {
        sectors[i].fs_off  = i * FLASH_SECTOR_SIZE;
        sectors[i].fs_size = FLASH_SECTOR_SIZE;
    }

    *count = num_sectors;
    return 0;
}

int flash_area_get_sector(const struct flash_area * area, uint32_t off, struct flash_sector * sector)
{
    if ((NULL == sector) || !flash_range_valid(area, off, 1U))
    {
        return -1;
    }

    sector->fs_off  = (off / FLASH_SECTOR_SIZE) * FLASH_SECTOR_SIZE;
    sector->fs_size = FLASH_SECTOR_SIZE;
    return 0;
}

int flash_area_id_from_multi_image_slot(int image_index, int slot)
{
    if (0 != image_index)
    {
        return -1;
    }

    switch (slot)
    {
        case 0:
            return FLASH_AREA_IMAGE_0_PRIMARY;
        case 1:
            return FLASH_AREA_IMAGE_0_SECONDARY;
        default:
            return -1;
    }
}

int flash_area_id_from_image_slot(int slot)
{
    return flash_area_id_from_multi_image_slot(0, slot);
}

int flash_area_id_to_multi_image_slot(int image_index, int area_id)
{
    if (0 != image_index)
    {
        return -1;
    }

    if (FLASH_AREA_IMAGE_0_PRIMARY == area_id)
    {
        return 0;
    }
    if (FLASH_AREA_IMAGE_0_SECONDARY == area_id)
    {
        return 1;
    }
    return -1;
}
