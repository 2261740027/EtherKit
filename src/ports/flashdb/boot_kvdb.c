#include "boot_kvdb.h"
#include "drv_flash.h"
#include "flashdb.h"

#include <string.h>

static struct fdb_kvdb g_db;
static drv_status_t g_status = DRV_ERR_NOT_INIT;

/* FAL adds the partition offset before calling the device. Check it again
 * here, including for callers using device operations directly. */
static bool range_valid(long offset, size_t size)
{
    return (offset >= (long) FLASH_BOOT_KVDB_OFFSET) &&
           (offset <= (long) FLASH_TOTAL_SIZE) &&
           (size <= FLASH_TOTAL_SIZE - (uint32_t) offset);
}

/* Some FlashDB scans ignore individual I/O return values. Latch the first
 * failure and block further changes until the next successful mount. */
static int io_result(drv_status_t status, size_t size)
{
    if ((DRV_OK == g_status) && (DRV_OK != status))
    {
        g_status = status;
    }
    return (DRV_OK == g_status) ? (int) size : -1;
}

static int flash_read(long offset, uint8_t * data, size_t size)
{
    if (!range_valid(offset, size))
    {
        return io_result(DRV_ERR_PARAM, size);
    }
    drv_status_t status = drv_flash_read((uint32_t) offset, data, (uint32_t) size);
    if ((DRV_OK != status) && (NULL != data))
    {
        /* Scans that ignore a failed read must not parse stale stack data. */
        memset(data, FLASH_ERASED_VALUE, size);
    }
    return io_result(status, size);
}

static int flash_write(long offset, const uint8_t * data, size_t size)
{
    if ((DRV_OK != g_status) || !range_valid(offset, size))
    {
        return io_result(DRV_ERR_PARAM, size);
    }
    return io_result(drv_flash_write((uint32_t) offset, data, (uint32_t) size), size);
}

static int flash_erase(long offset, size_t size)
{
    if ((DRV_OK != g_status) || !range_valid(offset, size))
    {
        return io_result(DRV_ERR_PARAM, size);
    }
    return io_result(drv_flash_erase((uint32_t) offset, (uint32_t) size), size);
}

const struct fal_flash_dev g_boot_flash = {
    .name       = FAL_QSPI_NAME,
    .addr       = 0U,
    .len        = FLASH_TOTAL_SIZE,
    .blk_size   = FLASH_SECTOR_SIZE,
    .ops        = { .read = flash_read, .write = flash_write, .erase = flash_erase },
    .write_gran = FDB_WRITE_GRAN,
};

/* The tail previously belonged to application storage. Only a completely
 * erased partition may be provisioned automatically. */
static drv_status_t check_blank(bool * blank)
{
    uint8_t buffer[256];
    *blank = false;
    for (uint32_t off = FLASH_BOOT_KVDB_OFFSET; off < FLASH_TOTAL_SIZE; off += sizeof(buffer))
    {
        drv_status_t status = drv_flash_read(off, buffer, sizeof(buffer));
        if (DRV_OK != status)
        {
            return status;
        }
        for (size_t i = 0U; i < sizeof(buffer); ++i)
        {
            if (FLASH_ERASED_VALUE != buffer[i])
            {
                return DRV_OK;
            }
        }
    }
    *blank = true;
    return DRV_OK;
}

drv_status_t boot_kvdb_init(void)
{
    if (DRV_OK == g_status)
    {
        return DRV_OK;
    }

    bool blank;
    g_status = check_blank(&blank);
    if (DRV_OK != g_status)
    {
        return g_status;
    }

    memset(&g_db, 0, sizeof(g_db));
    bool no_format = !blank;
    fdb_kvdb_control(&g_db, FDB_KVDB_CTRL_SET_NOT_FORMAT, &no_format);
    fdb_err_t result = fdb_kvdb_init(&g_db, "boot", FAL_BOOT_KVDB_NAME, NULL, NULL);
    if ((DRV_OK == g_status) && (FDB_NO_ERR != result))
    {
        g_status = DRV_ERR_NOT_INIT;
    }
    return g_status;
}

static bool key_valid(const char * key)
{
    /* FlashDB reserves the last byte of its name buffer for the terminator. */
    return (NULL != key) && ('\0' != key[0]) && (strlen(key) < FDB_KV_NAME_MAX);
}

drv_status_t boot_kvdb_read(const char * key, void * data, size_t size)
{
    if (DRV_OK != g_status)
    {
        return g_status;
    }
    if (!key_valid(key) || (NULL == data) || (0U == size) || (size >= FLASH_SECTOR_SIZE))
    {
        return DRV_ERR_PARAM;
    }

    struct fdb_kv kv;
    if ((NULL == fdb_kv_get_obj(&g_db, key, &kv)) || (kv.value_len != size))
    {
        return (DRV_OK == g_status) ? DRV_ERR : g_status;
    }

    struct fdb_blob blob;
    fdb_blob_make(&blob, data, size);
    if (size != fdb_blob_read(&g_db.parent, fdb_kv_to_blob(&kv, &blob)))
    {
        return DRV_ERR_IO;
    }
    return g_status;
}

static drv_status_t kv_result(fdb_err_t result)
{
    return (FDB_NO_ERR != result && DRV_OK == g_status) ? DRV_ERR : g_status;
}

drv_status_t boot_kvdb_write(const char * key, const void * data, size_t size)
{
    if (DRV_OK != g_status)
    {
        return g_status;
    }
    if (!key_valid(key) || (NULL == data) || (0U == size) || (size >= FLASH_SECTOR_SIZE))
    {
        return DRV_ERR_PARAM;
    }
    struct fdb_blob blob;
    return kv_result(fdb_kv_set_blob(&g_db, key, fdb_blob_make(&blob, data, size)));
}

drv_status_t boot_kvdb_delete(const char * key)
{
    if (DRV_OK != g_status)
    {
        return g_status;
    }
    return key_valid(key) ? kv_result(fdb_kv_del(&g_db, key)) : DRV_ERR_PARAM;
}
