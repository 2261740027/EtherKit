#include "boot_image.h"
#include "boot_config.h"
#include "boot_kvdb.h"
#include "drv_flash.h"
#include "flash_layout.h"

#define RECORD_RECEIVING  (0x52435631U)
#define RECORD_READY      (0x52445931U)

static const char record_key[] = "boot.app_a";
static uint32_t expected;
static uint32_t written;
static uint32_t erased;

bool boot_image_fits(uint32_t length)
{
    return (length > 0U) && (length <= FLASH_SLOT_SIZE) &&
           (length <= BOOT_RAM_END - BOOT_LOAD_ADDRESS);
}

drv_status_t boot_image_length(uint32_t * length)
{
    uint32_t record[2];
    drv_status_t status = boot_kvdb_read(record_key, record, sizeof(record));
    *length = 0U;
    if (DRV_OK != status)
    {
        return status;
    }
    if ((RECORD_READY != record[0]) || !boot_image_fits(record[1]))
    {
        return DRV_ERR;
    }
    *length = record[1];
    return DRV_OK;
}

static bool set_record(uint32_t state, uint32_t length)
{
    const uint32_t record[2] = {state, length};
    uint32_t check[2];
    return (DRV_OK == boot_kvdb_write(record_key, record, sizeof(record))) &&
           (DRV_OK == boot_kvdb_read(record_key, check, sizeof(check))) &&
           (check[0] == state) && (check[1] == length);
}

bool boot_image_begin(uint32_t length)
{
    expected = 0U;
    if (!boot_image_fits(length) || !set_record(RECORD_RECEIVING, length))
    {
        return false;
    }
    expected = length;
    written = 0U;
    erased = 0U;
    return true;
}

bool boot_image_append(const uint8_t * data, uint32_t length)
{
    if (!data || !length || (written >= expected) || (length > expected - written))
    {
        return false;
    }
    /* SOH and STX may be mixed, so a block can straddle a sector. */
    while (erased < written + length)
    {
        if ((erased > FLASH_SLOT_SIZE - FLASH_SECTOR_SIZE) ||
            (DRV_OK != drv_flash_erase(FLASH_SLOT_A_OFFSET + erased, FLASH_SECTOR_SIZE)))
        {
            expected = 0U;
            return false;
        }
        erased += FLASH_SECTOR_SIZE;
    }
    if (DRV_OK != drv_flash_write(FLASH_SLOT_A_OFFSET + written, data, length))
    {
        expected = 0U;
        return false;
    }
    written += length;
    return true;
}

bool boot_image_commit(void)
{
    if (!expected || (written != expected))
    {
        return false;
    }
    expected = 0U;
    return set_record(RECORD_READY, written);
}
