#include "flash_map_backend/flash_map_backend.h"
#include "sysflash/sysflash.h"

/* GD25LQ64E: 8MB total (0x000000 - 0x7FFFFF), 4KB uniform sectors.
 * Partition Layout:
 *   - Bootloader  : 0x000000 .. 0x07FFFF (512 KB)
 *   - Slot A (Pri): 0x080000 .. 0x1FFFFF (1.5 MB)
 *   - Slot B (Sec): 0x200000 .. 0x37FFFF (1.5 MB)
 *   - App Storage : 0x380000 .. 0x7FFFFF (4.5 MB)
 */
#define GD25LQ64E_SECTOR_SIZE    (4096U)
#define GD25LQ64E_WRITE_ALIGN    (1U)
#define GD25LQ64E_ERASED_VAL     (0xFFU)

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

int flash_area_open(uint8_t id, const struct flash_area ** area_outp)
{
    if (NULL == area_outp)
    {
        return -1;
    }

    for (size_t i = 0; i < (sizeof(g_flash_areas) / sizeof(g_flash_areas[0])); i++)
    {
        if (g_flash_areas[i].fa_id == id)
        {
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
    (void) fa;
    (void) off;
    (void) dst;
    (void) len;

    /* TODO: Implement read using g_qspi0 / xSPI0 memory-mapped region */
    return -1;
}

int flash_area_write(const struct flash_area * fa, uint32_t off, const void * src, uint32_t len)
{
    (void) fa;
    (void) off;
    (void) src;
    (void) len;

    /* TODO: Implement page program using R_XSPI_QSPI_Write(&g_qspi0_ctrl, ...) */
    return -1;
}

int flash_area_erase(const struct flash_area * fa, uint32_t off, uint32_t len)
{
    (void) fa;
    (void) off;
    (void) len;

    /* TODO: Implement sector erase using R_XSPI_QSPI_Erase(&g_qspi0_ctrl, ...) */
    return -1;
}

uint32_t flash_area_align(const struct flash_area * area)
{
    (void) area;
    return GD25LQ64E_WRITE_ALIGN;
}

uint8_t flash_area_erased_val(const struct flash_area * area)
{
    (void) area;
    return GD25LQ64E_ERASED_VAL;
}

int flash_area_get_sectors(int fa_id, uint32_t * count, struct flash_sector * sectors)
{
    const struct flash_area * fa = NULL;

    if ((NULL == count) || (NULL == sectors) || (0 != flash_area_open((uint8_t) fa_id, &fa)))
    {
        return -1;
    }

    uint32_t num_sectors = fa->fa_size / GD25LQ64E_SECTOR_SIZE;
    if (num_sectors > *count)
    {
        return -1;
    }

    for (uint32_t i = 0; i < num_sectors; i++)
    {
        sectors[i].fs_off  = i * GD25LQ64E_SECTOR_SIZE;
        sectors[i].fs_size = GD25LQ64E_SECTOR_SIZE;
    }

    *count = num_sectors;
    return 0;
}

int flash_area_get_sector(const struct flash_area * area, uint32_t off, struct flash_sector * sector)
{
    if ((NULL == area) || (NULL == sector) || (off >= area->fa_size))
    {
        return -1;
    }

    sector->fs_off  = (off / GD25LQ64E_SECTOR_SIZE) * GD25LQ64E_SECTOR_SIZE;
    sector->fs_size = GD25LQ64E_SECTOR_SIZE;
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
