#include "hal_data.h"
#include "drv_flash.h"
#include "mcuboot_flash_port.h"
#include "flash_map_backend/flash_map_backend.h"
#include "sysflash/sysflash.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

uint8_t mock_flash[0x800000U];
int g_qspi0_ctrl;
const int g_qspi0_cfg = 0;

static bool opened, stuck_busy, status_error, open_error, close_error;
static bool write_error, erase_error, protected_region;
static unsigned open_calls, close_calls, write_calls, erase_calls, busy_polls;
static uint32_t delay_us, erase_sizes[16];

fsp_err_t R_XSPI_QSPI_Open(int * ctrl, const int * cfg)
{
    (void) ctrl;
    (void) cfg;
    open_calls++;
    if (open_error) return FSP_ERR_TEST;
    if (opened) return FSP_ERR_ALREADY_OPEN;
    opened = true;
    return FSP_SUCCESS;
}

fsp_err_t R_XSPI_QSPI_Close(int * ctrl)
{
    (void) ctrl;
    close_calls++;
    if (close_error) return FSP_ERR_TEST;
    opened = false;
    return FSP_SUCCESS;
}

fsp_err_t R_XSPI_QSPI_StatusGet(int * ctrl, spi_flash_status_t * status)
{
    (void) ctrl;
    if (!opened || status_error) return FSP_ERR_TEST;
    status->write_in_progress = stuck_busy || (busy_polls > 0U);
    if (busy_polls > 0U) busy_polls--;
    return FSP_SUCCESS;
}

fsp_err_t R_XSPI_QSPI_Write(int * ctrl, const uint8_t * src, uint8_t * dst, uint32_t len)
{
    (void) ctrl;
    assert(opened && !stuck_busy && busy_polls == 0U);
    assert(dst >= mock_flash + FLASH_AREA_BOOTLOADER_SIZE);
    assert(dst + len <= mock_flash + sizeof(mock_flash));
    size_t offset = (size_t) (dst - mock_flash);
    assert(len > 0U && len <= 64U && (offset % 256U) + len <= 256U);
    if (len % 4U == 0U) assert(((uintptr_t) src % 4U) == 0U && offset % 4U == 0U);
    else if (len % 2U == 0U) assert(((uintptr_t) src % 2U) == 0U && offset % 2U == 0U);
    write_calls++;
    if (write_error) return FSP_ERR_TEST;
    if (!protected_region)
        for (uint32_t i = 0U; i < len; i++) dst[i] &= src[i];
    busy_polls = 2U;
    return FSP_SUCCESS;
}

fsp_err_t R_XSPI_QSPI_Erase(int * ctrl, uint8_t * dst, uint32_t len)
{
    (void) ctrl;
    assert(opened && !stuck_busy && busy_polls == 0U);
    assert(len == 4096U || len == 32768U || len == 65536U);
    assert((size_t) (dst - mock_flash) % len == 0U);
    assert(dst >= mock_flash + FLASH_AREA_BOOTLOADER_SIZE);
    assert(dst + len <= mock_flash + sizeof(mock_flash));
    assert(erase_calls < sizeof(erase_sizes) / sizeof(erase_sizes[0]));
    erase_sizes[erase_calls++] = len;
    if (erase_error) return FSP_ERR_TEST;
    if (!protected_region) memset(dst, 0xFF, len);
    busy_polls = 2U;
    return FSP_SUCCESS;
}

void R_BSP_SoftwareDelay(uint32_t delay, int units)
{
    assert(units == BSP_DELAY_UNITS_MICROSECONDS);
    delay_us += delay;
}

static void reset(void)
{
    stuck_busy = status_error = close_error = false;
    busy_polls = 0U;
    mcuboot_flash_deinit();
    opened = open_error = write_error = erase_error = protected_region = false;
    open_calls = close_calls = write_calls = erase_calls = 0U;
    delay_us = 0U;
    memset(mock_flash, 0xFF, sizeof(mock_flash));
}

static const struct flash_area * area_open(uint8_t id)
{
    const struct flash_area * area = NULL;
    assert(flash_area_open(id, &area) == 0 && area != NULL);
    return area;
}

static void test_init_and_failures(void)
{
    reset();
    const struct flash_area * area = (const struct flash_area *) (uintptr_t) 1U;
    assert(flash_area_open(255U, &area) == -1 && area == NULL && open_calls == 0U);
    open_error = true;
    assert(mcuboot_flash_init() == -1);
    open_error = false;
    status_error = true;
    assert(mcuboot_flash_init() == -1 && close_calls == 1U);
    status_error = false;
    stuck_busy = true;
    assert(mcuboot_flash_init() == -1 && delay_us == 5000000U);
    stuck_busy = false;
    assert(mcuboot_flash_init() == 0);
    unsigned calls = open_calls;
    assert(mcuboot_flash_init() == 0 && calls == open_calls);
    stuck_busy = true;
    calls = close_calls;
    mcuboot_flash_deinit();
    assert(close_calls == calls && opened);
    stuck_busy = false;
    close_error = true;
    mcuboot_flash_deinit();
    assert(opened);
    close_error = false;
    mcuboot_flash_deinit();
    assert(!opened);

    reset();
    opened = true; /* Another component owns the FSP instance. */
    assert(mcuboot_flash_init() == 0);
    mcuboot_flash_deinit();
    assert(opened && close_calls == 0U);
}

static void test_driver_contract(void)
{
    reset();
    uint8_t byte = 0U;
    /* Direct chip offsets must remain protected without an MCUboot descriptor. */
    assert(drv_flash_write(0x7FFFFU, &byte, 1U) == DRV_ERR_PROTECTED);
    assert(drv_flash_erase(0U, 4096U) == DRV_ERR_PROTECTED);
    assert(drv_flash_read(0x7FFFFFU, &byte, 2U) == DRV_ERR_PARAM);
    assert(drv_flash_write(UINT32_MAX, &byte, 1U) == DRV_ERR_PARAM);
    assert(drv_flash_erase(0x80001U, 4096U) == DRV_ERR_PARAM);
    assert(open_calls == 0U && write_calls == 0U && erase_calls == 0U);

    stuck_busy = true;
    assert(drv_flash_init() == DRV_ERR_TIMEOUT);
    stuck_busy = false;
    assert(drv_flash_read(0U, &byte, 1U) == DRV_OK && byte == 0xFFU);
    status_error = true;
    assert(drv_flash_read(0U, &byte, 1U) == DRV_ERR_IO);
    status_error = false;
    assert(drv_flash_deinit() == DRV_OK);
}

static void test_write_read_boundaries(void)
{
    static const uint32_t offsets[] = {0U, 1U, 2U, 3U, 63U, 64U, 255U, 256U, 4095U};
    static const uint32_t lengths[] = {1U, 2U, 3U, 4U, 63U, 64U, 65U, 255U, 256U, 257U, 1025U};
    uint8_t input[1030], output[1030];
    for (unsigned i = 0U; i < sizeof(input); i++) input[i] = (uint8_t) (i * 37U);
    for (unsigned i = 0U; i < sizeof(offsets) / sizeof(offsets[0]); i++)
        for (unsigned j = 0U; j < sizeof(lengths) / sizeof(lengths[0]); j++)
        {
            reset();
            const struct flash_area * area = area_open(FLASH_AREA_IMAGE_0_SECONDARY);
            uint8_t * dst = mock_flash + area->fa_off + offsets[i];
            /* Exercise unaligned source and destination buffers and odd tails. */
            assert(flash_area_write(area, offsets[i], input + 1, lengths[j]) == 0);
            assert(dst[-1] == 0xFF && dst[lengths[j]] == 0xFF);
            memset(output, 0xA5, sizeof(output));
            assert(flash_area_read(area, offsets[i], output + 1, lengths[j]) == 0);
            assert(memcmp(input + 1, output + 1, lengths[j]) == 0);
            assert(output[0] == 0xA5 && output[lengths[j] + 1U] == 0xA5);
        }

    reset();
    const struct flash_area * area = area_open(FLASH_AREA_APP_STORAGE);
    assert(area->fa_off + area->fa_size == 0x7F8000U);
    assert(flash_area_erase(area, area->fa_size, 4096U) == -1);
    struct flash_area old_storage = *area;
    old_storage.fa_size += 32768U;
    assert(flash_area_write(&old_storage, area->fa_size, input, 1U) == -1);
    assert(flash_area_erase(&old_storage, area->fa_size, 4096U) == -1);
    assert(flash_area_write(area, area->fa_size - 1U, input, 1U) == 0);
    assert(flash_area_read(area, area->fa_size - 1U, output, 1U) == 0 && output[0] == input[0]);
    assert(flash_area_write(area, area->fa_size, input, 0U) == 0);
    assert(flash_area_read(area, area->fa_size, output, 0U) == 0);
    assert(flash_area_write(area, area->fa_size, input, 1U) == -1);
    assert(flash_area_read(area, UINT32_MAX, output, 2U) == -1);
    assert(flash_area_write(area, 0U, input, UINT32_MAX) == -1);
    assert(flash_area_read(NULL, 0U, output, 1U) == -1);
    assert(flash_area_write(area, 0U, NULL, 1U) == -1);

    protected_region = true;
    assert(flash_area_write(area, 0U, input, 1U) == -1);
    protected_region = false;
    mock_flash[area->fa_off] = 0U;
    input[0] = 0xFF;
    assert(flash_area_write(area, 0U, input, 1U) == -1); /* NOR 0 -> 1. */
    write_error = true;
    assert(flash_area_write(area, 1U, input, 1U) == -1);
    write_error = false;
    status_error = true;
    unsigned calls = write_calls;
    assert(flash_area_write(area, 1U, input, 1U) == -1 && write_calls == calls);
    assert(flash_area_read(area, 0U, output, 1U) == -1);
}

static void test_erase_and_partitions(void)
{
    reset();
    const struct flash_area * area = area_open(FLASH_AREA_IMAGE_0_PRIMARY);
    uint32_t len = 65536U + 32768U + 4096U;
    memset(mock_flash + area->fa_off, 0, len);
    assert(flash_area_erase(area, 0U, len) == 0 && erase_calls == 3U);
    assert(erase_sizes[0] == 65536U && erase_sizes[1] == 32768U && erase_sizes[2] == 4096U);
    erase_calls = 0U;
    assert(flash_area_erase(area, 4096U, 65536U) == 0 && erase_calls == 9U);
    assert(erase_sizes[0] == 4096U && erase_sizes[7] == 32768U && erase_sizes[8] == 4096U);
    assert(flash_area_erase(area, 1U, 4096U) == -1);
    assert(flash_area_erase(area, 0U, 1U) == -1);
    assert(flash_area_erase(area, area->fa_size, 4096U) == -1);
    memset(mock_flash + area->fa_off, 0, 4096U);
    protected_region = true;
    assert(flash_area_erase(area, 0U, 4096U) == -1);
    protected_region = false;
    erase_error = true;
    assert(flash_area_erase(area, 0U, 4096U) == -1);

    uint8_t byte = 0;
    const struct flash_area * boot = area_open(FLASH_AREA_BOOTLOADER);
    assert(flash_area_write(boot, 0U, &byte, 1U) == -1);
    assert(flash_area_erase(boot, 0U, 4096U) == -1);
    struct flash_area bad = *area;
    bad.fa_off = 0U; /* A changed ID must not bypass physical boot protection. */
    assert(flash_area_write(&bad, 0U, &byte, 1U) == -1);
    assert(flash_area_erase(&bad, 0U, 4096U) == -1);
    bad.fa_off = UINT32_MAX - 7U;
    assert(flash_area_read(&bad, 8U, &byte, 1U) == -1);
    bad = *area;
    bad.fa_device_id = 1U;
    assert(flash_area_read(&bad, 0U, &byte, 1U) == -1);

    struct flash_sector sectors[384];
    uint32_t count = 383U;
    assert(flash_area_get_sectors(area->fa_id, &count, sectors) == -1);
    count = 384U;
    assert(flash_area_get_sectors(area->fa_id, &count, sectors) == 0 && count == 384U);
    assert(sectors[383].fs_off == 383U * 4096U && sectors[383].fs_size == 4096U);
    assert(flash_area_get_sectors(257, &count, sectors) == -1);
    assert(flash_area_get_sector(area, 4097U, sectors) == 0 && sectors[0].fs_off == 4096U);
    assert(flash_area_get_sector(area, area->fa_size, sectors) == -1);
    assert(flash_area_get_sector(&bad, 0U, sectors) == -1);
}

int main(void)
{
    test_init_and_failures();
    test_driver_contract();
    test_write_read_boundaries();
    test_erase_and_partitions();
    reset();
    puts("flash port: initialization, 99 read/write boundary cases, erase, protection and failures passed");
    return 0;
}
