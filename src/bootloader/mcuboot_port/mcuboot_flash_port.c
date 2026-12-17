#include "flash_map_backend/flash_map_backend.h"
#include "sysflash/sysflash.h"
#include "mcuboot_flash_port.h"
#include "hal_data.h"

#include <stdbool.h>
#include <string.h>

/* GD25LQ64E: 8MB total (0x000000 - 0x7FFFFF), 4KB uniform sectors, 256B page.
 * Partition Layout:
 *   - Bootloader  : 0x000000 .. 0x07FFFF (512 KB)
 *   - Slot A (Pri): 0x080000 .. 0x1FFFFF (1.5 MB)
 *   - Slot B (Sec): 0x200000 .. 0x37FFFF (1.5 MB)
 *   - App Storage : 0x380000 .. 0x7FFFFF (4.5 MB)
 *
 * All accesses go through the xSPI0 Non-Cacheable Mirror region (0x40000000)
 * because the current BSP configures this alias as Normal Non-cacheable memory.
 * The 0x60000000 alias is Write-back/Write-allocate in this project.
 */
#define GD25LQ64E_TOTAL_SIZE          (0x800000U)
#define GD25LQ64E_PAGE_SIZE           (256U)
#define GD25LQ64E_SECTOR_SIZE         (4096U)
#define GD25LQ64E_BLOCK_32K_SIZE      (32768U)
#define GD25LQ64E_BLOCK_64K_SIZE      (65536U)
#define GD25LQ64E_WRITE_ALIGN         (1U)
#define GD25LQ64E_ERASED_VAL          (0xFFU)

/* RZ/N2L r_xspi_qspi max bytes per single R_XSPI_QSPI_Write() call */
#define XSPI0_MAX_WRITE_CHUNK         (64U)
#define XSPI0_MIRROR_BASE             (BSP_FEATURE_XSPI_DEVICE_0_MIRROR_START_ADDRESS)

/* Timeouts (GD25LQ64E max: page program 3 ms, 4KB erase 400 ms, 64KB erase 2000 ms) */
#define QSPI_STATUS_POLL_US           (50U)
#define QSPI_WRITE_TIMEOUT_MS         (100U)
#define QSPI_ERASE_TIMEOUT_MS         (5000U)

static bool g_qspi0_opened = false;
static bool g_qspi0_owned = false;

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

    /* Subtraction keeps malformed descriptors and lengths from wrapping. */
    if ((fa->fa_off > GD25LQ64E_TOTAL_SIZE) ||
        (fa->fa_size > (GD25LQ64E_TOTAL_SIZE - fa->fa_off)))
    {
        return false;
    }

    if ((off > fa->fa_size) || (len > (fa->fa_size - off)))
    {
        return false;
    }

    return true;
}

static bool flash_range_writable(const struct flash_area * fa, uint32_t off, uint32_t len)
{
    return flash_range_valid(fa, off, len) &&
           (FLASH_AREA_BOOTLOADER != fa->fa_id) &&
           ((fa->fa_off + off) >= (FLASH_AREA_BOOTLOADER_OFFSET + FLASH_AREA_BOOTLOADER_SIZE));
}

static int qspi0_wait_ready(uint32_t timeout_ms)
{
    spi_flash_status_t status = {.write_in_progress = true};
    uint32_t           max_polls = (timeout_ms * 1000U) / QSPI_STATUS_POLL_US;

    for (uint32_t i = 0U; i <= max_polls; i++)
    {
        fsp_err_t err = R_XSPI_QSPI_StatusGet(&g_qspi0_ctrl, &status);
        if (FSP_SUCCESS != err)
        {
            return -1;
        }

        if (!status.write_in_progress)
        {
            /* Order later mapped reads after completion of the peripheral access. */
            __DSB();
            return 0;
        }

        if (i == max_polls)
        {
            break;
        }

        MCUBOOT_WATCHDOG_FEED();
        R_BSP_SoftwareDelay(QSPI_STATUS_POLL_US, BSP_DELAY_UNITS_MICROSECONDS);
    }

    return -1;
}

int mcuboot_flash_init(void)
{
    if (g_qspi0_opened)
    {
        return 0;
    }

    fsp_err_t err = R_XSPI_QSPI_Open(&g_qspi0_ctrl, &g_qspi0_cfg);
    if ((FSP_SUCCESS != err) && (FSP_ERR_ALREADY_OPEN != err))
    {
        return -1;
    }

    /* A previous session may have left an erase in progress. Do not publish
     * initialized state until the device is ready, so failure remains retryable. */
    if (0 != qspi0_wait_ready(QSPI_ERASE_TIMEOUT_MS))
    {
        if (FSP_SUCCESS == err)
        {
            (void) R_XSPI_QSPI_Close(&g_qspi0_ctrl);
        }

        return -1;
    }

    g_qspi0_owned  = (FSP_SUCCESS == err);
    g_qspi0_opened = true;
    return 0;
}

void mcuboot_flash_deinit(void)
{
    if (g_qspi0_opened)
    {
        if (0 != qspi0_wait_ready(QSPI_ERASE_TIMEOUT_MS))
        {
            return;
        }

        /* Leave an instance opened by another component under its ownership. */
        if (g_qspi0_owned && (FSP_SUCCESS != R_XSPI_QSPI_Close(&g_qspi0_ctrl)))
        {
            return;
        }

        g_qspi0_opened = false;
        g_qspi0_owned  = false;
    }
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
    if ((NULL == dst) || !flash_range_valid(fa, off, len))
    {
        return -1;
    }

    if (0U == len)
    {
        return 0;
    }

    if (0 != mcuboot_flash_init())
    {
        return -1;
    }

    if (0 != qspi0_wait_ready(QSPI_ERASE_TIMEOUT_MS))
    {
        return -1;
    }

    /* Use explicit byte loads, as in drv_n2l_flash.c, for arbitrary addresses
     * and lengths without libc issuing wider or speculative mapped accesses. */
    const volatile uint8_t * src =
        (const volatile uint8_t *) (uintptr_t) (XSPI0_MIRROR_BASE + fa->fa_off + off);
    uint8_t * p_dst = (uint8_t *) dst;
    for (uint32_t i = 0U; i < len; i++)
    {
        p_dst[i] = src[i];
    }

    return 0;
}

int flash_area_write(const struct flash_area * fa, uint32_t off, const void * src, uint32_t len)
{
    if ((NULL == src) || !flash_range_writable(fa, off, len))
    {
        return -1;
    }

    if (0U == len)
    {
        return 0;
    }

    if (0 != mcuboot_flash_init())
    {
        return -1;
    }

    if (0 != qspi0_wait_ready(QSPI_ERASE_TIMEOUT_MS))
    {
        return -1;
    }

    const uint8_t * p_src     = (const uint8_t *) src;
    uint32_t        cur_off   = fa->fa_off + off;
    uint32_t        remaining = len;
    uint32_t        aligned_buf[XSPI0_MAX_WRITE_CHUNK / sizeof(uint32_t)];

    while (remaining > 0U)
    {
        uint32_t page_rem = GD25LQ64E_PAGE_SIZE - (cur_off % GD25LQ64E_PAGE_SIZE);
        uint32_t chunk    = remaining;

        if (chunk > page_rem)
        {
            chunk = page_rem;
        }
        if (chunk > XSPI0_MAX_WRITE_CHUNK)
        {
            chunk = XSPI0_MAX_WRITE_CHUNK;
        }

        /* Ensure R_XSPI_QSPI_Write() word/half-word casts always see aligned addresses:
         *  - If dest is not 4-byte aligned, write 1 byte at a time until aligned.
         *  - Once aligned and chunk >= 4, round down to a multiple of 4 bytes.
         *  - Copy source data into 4-byte aligned local buffer.
         */
        if (0U != (cur_off & 3U))
        {
            chunk = 1U;
        }
        else if (chunk >= 4U)
        {
            chunk &= ~3U;
        }
        else if (chunk == 3U)
        {
            chunk = 1U;
        }

        memcpy(aligned_buf, p_src, chunk);

        uint8_t * p_dest = (uint8_t *) (uintptr_t) (XSPI0_MIRROR_BASE + cur_off);
        fsp_err_t err    = R_XSPI_QSPI_Write(&g_qspi0_ctrl, (const uint8_t *) aligned_buf, p_dest, chunk);
        if (FSP_SUCCESS != err)
        {
            return -1;
        }

        if (0 != qspi0_wait_ready(QSPI_WRITE_TIMEOUT_MS))
        {
            return -1;
        }

        /* WIP becoming clear alone does not detect a protected flash region
         * or an attempted 0-to-1 transition. Verify the programmed bytes. */
        const volatile uint8_t * p_verify = (const volatile uint8_t *) p_dest;
        const uint8_t * p_expected = (const uint8_t *) aligned_buf;
        for (uint32_t i = 0U; i < chunk; i++)
        {
            if (p_verify[i] != p_expected[i])
            {
                return -1;
            }
        }

        p_src     += chunk;
        cur_off   += chunk;
        remaining -= chunk;
    }

    return 0;
}

int flash_area_erase(const struct flash_area * fa, uint32_t off, uint32_t len)
{
    if (!flash_range_writable(fa, off, len))
    {
        return -1;
    }

    if ((0U != ((fa->fa_off + off) % GD25LQ64E_SECTOR_SIZE)) ||
        (0U != (len % GD25LQ64E_SECTOR_SIZE)))
    {
        return -1;
    }

    if (0U == len)
    {
        return 0;
    }

    if (0 != mcuboot_flash_init())
    {
        return -1;
    }

    if (0 != qspi0_wait_ready(QSPI_ERASE_TIMEOUT_MS))
    {
        return -1;
    }

    uint32_t cur_off   = fa->fa_off + off;
    uint32_t remaining = len;

    while (remaining > 0U)
    {
        uint32_t erase_size = GD25LQ64E_SECTOR_SIZE;

        if ((0U == (cur_off % GD25LQ64E_BLOCK_64K_SIZE)) && (remaining >= GD25LQ64E_BLOCK_64K_SIZE))
        {
            erase_size = GD25LQ64E_BLOCK_64K_SIZE;
        }
        else if ((0U == (cur_off % GD25LQ64E_BLOCK_32K_SIZE)) && (remaining >= GD25LQ64E_BLOCK_32K_SIZE))
        {
            erase_size = GD25LQ64E_BLOCK_32K_SIZE;
        }

        uint8_t * p_addr = (uint8_t *) (uintptr_t) (XSPI0_MIRROR_BASE + cur_off);
        fsp_err_t err    = R_XSPI_QSPI_Erase(&g_qspi0_ctrl, p_addr, erase_size);
        if (FSP_SUCCESS != err)
        {
            return -1;
        }

        if (0 != qspi0_wait_ready(QSPI_ERASE_TIMEOUT_MS))
        {
            return -1;
        }

        const volatile uint8_t * p_verify = (const volatile uint8_t *) p_addr;
        for (uint32_t i = 0U; i < erase_size; i++)
        {
            if (GD25LQ64E_ERASED_VAL != p_verify[i])
            {
                return -1;
            }
        }

        cur_off   += erase_size;
        remaining -= erase_size;
    }

    return 0;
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

    if ((NULL == count) || (NULL == sectors) || (fa_id < 0) || (fa_id > UINT8_MAX) ||
        (0 != flash_area_open((uint8_t) fa_id, &fa)))
    {
        return -1;
    }

    uint32_t num_sectors = fa->fa_size / GD25LQ64E_SECTOR_SIZE;
    if (num_sectors > *count)
    {
        return -1;
    }

    for (uint32_t i = 0U; i < num_sectors; i++)
    {
        sectors[i].fs_off  = i * GD25LQ64E_SECTOR_SIZE;
        sectors[i].fs_size = GD25LQ64E_SECTOR_SIZE;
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
