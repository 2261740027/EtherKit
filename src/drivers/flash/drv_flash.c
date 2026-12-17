#include "drv_flash.h"
#include "flash_layout.h"
#include "board_config.h"
#include "hal_data.h"

#include <stdbool.h>
#include <string.h>

/* The BSP configures the xSPI0 mirror (0x40000000) as non-cacheable.
 * The other alias (0x60000000) is write-back in this project. */
#define GD25LQ64E_PAGE_SIZE           (256U)
#define GD25LQ64E_BLOCK_32K_SIZE      (32768U)
#define GD25LQ64E_BLOCK_64K_SIZE      (65536U)

/* RZ/N2L r_xspi_qspi max bytes per single R_XSPI_QSPI_Write() call */
#define XSPI0_MAX_WRITE_CHUNK         (64U)
#define XSPI0_MIRROR_BASE             (BSP_FEATURE_XSPI_DEVICE_0_MIRROR_START_ADDRESS)

/* Timeouts (GD25LQ64E max: page program 3 ms, 4KB erase 400 ms, 64KB erase 2000 ms) */
#define QSPI_STATUS_POLL_US           (50U)
#define QSPI_WRITE_TIMEOUT_MS         (100U)
#define QSPI_ERASE_TIMEOUT_MS         (5000U)

static bool g_qspi0_opened = false;
static bool g_qspi0_owned = false;

static drv_status_t qspi0_wait_ready(uint32_t timeout_ms)
{
    spi_flash_status_t status = {.write_in_progress = true};
    uint32_t           max_polls = (timeout_ms * 1000U) / QSPI_STATUS_POLL_US;

    for (uint32_t i = 0U; i <= max_polls; i++)
    {
        fsp_err_t err = R_XSPI_QSPI_StatusGet(&g_qspi0_ctrl, &status);
        if (FSP_SUCCESS != err)
        {
            return DRV_ERR_IO;
        }

        if (!status.write_in_progress)
        {
            /* Order later mapped reads after completion of the peripheral access. */
            __DSB();
            return DRV_OK;
        }

        if (i == max_polls)
        {
            break;
        }

        BOARD_WATCHDOG_FEED();
        R_BSP_SoftwareDelay(QSPI_STATUS_POLL_US, BSP_DELAY_UNITS_MICROSECONDS);
    }

    return DRV_ERR_TIMEOUT;
}

drv_status_t drv_flash_init(void)
{
    if (g_qspi0_opened)
    {
        return DRV_OK;
    }

    fsp_err_t err = R_XSPI_QSPI_Open(&g_qspi0_ctrl, &g_qspi0_cfg);
    if ((FSP_SUCCESS != err) && (FSP_ERR_ALREADY_OPEN != err))
    {
        return DRV_ERR_IO;
    }

    /* A previous session may have left an erase in progress. Do not publish
     * initialized state until the device is ready, so failure remains retryable. */
    drv_status_t status = qspi0_wait_ready(QSPI_ERASE_TIMEOUT_MS);
    if (DRV_OK != status)
    {
        if (FSP_SUCCESS == err)
        {
            (void) R_XSPI_QSPI_Close(&g_qspi0_ctrl);
        }

        return status;
    }

    g_qspi0_owned  = (FSP_SUCCESS == err);
    g_qspi0_opened = true;
    return DRV_OK;
}

drv_status_t drv_flash_deinit(void)
{
    if (g_qspi0_opened)
    {
        drv_status_t status = qspi0_wait_ready(QSPI_ERASE_TIMEOUT_MS);
        if (DRV_OK != status)
        {
            return status;
        }

        /* Leave an instance opened by another component under its ownership. */
        if (g_qspi0_owned && (FSP_SUCCESS != R_XSPI_QSPI_Close(&g_qspi0_ctrl)))
        {
            return DRV_ERR_IO;
        }

        g_qspi0_opened = false;
        g_qspi0_owned  = false;
    }
    return DRV_OK;
}

static bool range_valid(uint32_t off, uint32_t len)
{
    return (off <= FLASH_TOTAL_SIZE) && (len <= (FLASH_TOTAL_SIZE - off));
}

static drv_status_t prepare_access(void)
{
    drv_status_t status = drv_flash_init();
    return (DRV_OK == status) ? qspi0_wait_ready(QSPI_ERASE_TIMEOUT_MS) : status;
}

drv_status_t drv_flash_read(uint32_t off, void * dst, uint32_t len)
{
    if ((NULL == dst) || !range_valid(off, len))
    {
        return DRV_ERR_PARAM;
    }

    if (0U == len)
    {
        return DRV_OK;
    }

    drv_status_t status = prepare_access();
    if (DRV_OK != status)
    {
        return status;
    }

    /* Use explicit byte loads, as in drv_n2l_flash.c, for arbitrary addresses
     * and lengths without libc issuing wider or speculative mapped accesses. */
    const volatile uint8_t * src =
        (const volatile uint8_t *) (uintptr_t) (XSPI0_MIRROR_BASE + off);
    uint8_t * p_dst = (uint8_t *) dst;
    for (uint32_t i = 0U; i < len; i++)
    {
        p_dst[i] = src[i];
    }

    return DRV_OK;
}

drv_status_t drv_flash_write(uint32_t off, const void * src, uint32_t len)
{
    if ((NULL == src) || !range_valid(off, len))
    {
        return DRV_ERR_PARAM;
    }

    if (off < (FLASH_BOOT_OFFSET + FLASH_BOOT_SIZE))
    {
        return DRV_ERR_PROTECTED;
    }

    if (0U == len)
    {
        return DRV_OK;
    }

    drv_status_t status = prepare_access();
    if (DRV_OK != status)
    {
        return status;
    }

    const uint8_t * p_src     = (const uint8_t *) src;
    uint32_t        cur_off   = off;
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
            return DRV_ERR_IO;
        }

        status = qspi0_wait_ready(QSPI_WRITE_TIMEOUT_MS);
        if (DRV_OK != status)
        {
            return status;
        }

        /* WIP becoming clear alone does not detect a protected flash region
         * or an attempted 0-to-1 transition. Verify the programmed bytes. */
        const volatile uint8_t * p_verify = (const volatile uint8_t *) p_dest;
        const uint8_t * p_expected = (const uint8_t *) aligned_buf;
        for (uint32_t i = 0U; i < chunk; i++)
        {
            if (p_verify[i] != p_expected[i])
            {
                return DRV_ERR_IO;
            }
        }

        p_src     += chunk;
        cur_off   += chunk;
        remaining -= chunk;
    }

    return DRV_OK;
}

drv_status_t drv_flash_erase(uint32_t off, uint32_t len)
{
    if (!range_valid(off, len))
    {
        return DRV_ERR_PARAM;
    }

    if (off < (FLASH_BOOT_OFFSET + FLASH_BOOT_SIZE))
    {
        return DRV_ERR_PROTECTED;
    }

    if ((0U != (off % FLASH_SECTOR_SIZE)) || (0U != (len % FLASH_SECTOR_SIZE)))
    {
        return DRV_ERR_PARAM;
    }

    if (0U == len)
    {
        return DRV_OK;
    }

    drv_status_t status = prepare_access();
    if (DRV_OK != status)
    {
        return status;
    }

    uint32_t cur_off   = off;
    uint32_t remaining = len;

    while (remaining > 0U)
    {
        uint32_t erase_size = FLASH_SECTOR_SIZE;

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
            return DRV_ERR_IO;
        }

        status = qspi0_wait_ready(QSPI_ERASE_TIMEOUT_MS);
        if (DRV_OK != status)
        {
            return status;
        }

        const volatile uint8_t * p_verify = (const volatile uint8_t *) p_addr;
        for (uint32_t i = 0U; i < erase_size; i++)
        {
            if (FLASH_ERASED_VALUE != p_verify[i])
            {
                return DRV_ERR_IO;
            }
        }

        cur_off   += erase_size;
        remaining -= erase_size;
    }

    return DRV_OK;
}
