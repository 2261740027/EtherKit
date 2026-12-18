#include "boot_upgrade.h"
#include "boot_config.h"
#include "boot_image.h"
#include "boot_kvdb.h"
#include "drv_flash.h"
#include "drv_uart.h"
#include "drv_system.h"
#include "flash_layout.h"
#include "crc16.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint8_t input[2 * FLASH_SLOT_SIZE], output[20000], slot[FLASH_SLOT_SIZE];
static size_t pos, end, sent;
static uint32_t kv[2], writes, erases;
static int fail_record, fail_write;

void drv_system_delay_us(uint32_t us) { (void) us; }

drv_status_t drv_uart_read(uint8_t * data, uint32_t len, uint32_t * count)
{
    if (len > end - pos) len = (uint32_t) (end - pos);
    if (len > 31) len = 31;
    memcpy(data, input + pos, len);
    pos += len;
    *count = len;
    return DRV_OK;
}

drv_status_t drv_uart_write(const uint8_t * data, uint32_t len, uint32_t * count)
{
    assert(sent + len <= sizeof(output));
    memcpy(output + sent, data, len);
    sent += len;
    *count = len;
    return DRV_OK;
}

drv_status_t boot_kvdb_read(const char * key, void * data, size_t size)
{
    assert(!strcmp(key, "boot.app_a") && size == sizeof(kv));
    memcpy(data, kv, size);
    return DRV_OK;
}

drv_status_t boot_kvdb_write(const char * key, const void * data, size_t size)
{
    assert(!strcmp(key, "boot.app_a") && size == sizeof(kv));
    if (fail_record && !--fail_record) return DRV_ERR_IO;
    memcpy(kv, data, size);
    return DRV_OK;
}

drv_status_t drv_flash_erase(uint32_t off, uint32_t len)
{
    uint32_t n;
    assert(boot_image_length(&n) == DRV_ERR);
    assert(len == FLASH_SECTOR_SIZE && off == FLASH_SLOT_A_OFFSET + erases * len);
    assert(off + len <= FLASH_SLOT_B_OFFSET);
    memset(slot + erases++ * len, 0xff, len);
    return DRV_OK;
}

drv_status_t drv_flash_write(uint32_t off, const void * src, uint32_t len)
{
    assert(off == FLASH_SLOT_A_OFFSET + writes && writes + len <= sizeof(slot));
    assert(writes + len <= erases * FLASH_SECTOR_SIZE);
    if (fail_write) return DRV_ERR_IO;
    memcpy(slot + writes, src, len);
    writes += len;
    return DRV_OK;
}

static void block(uint8_t seq, const uint8_t * bytes, size_t size)
{
    assert(end + size + 5 <= sizeof(input));
    input[end++] = size == 128 ? 1 : 2;
    input[end++] = seq;
    input[end++] = (uint8_t) ~seq;
    memcpy(input + end, bytes, size);
    end += size;
    uint16_t crc = crc16_ccitt(0, bytes, size);
    input[end++] = (uint8_t) (crc >> 8);
    input[end++] = (uint8_t) crc;
}

static void start(const char * length)
{
    uint8_t info[128] = "app.bin";
    strcpy((char *)info + 8, length);
    pos = end = sent = writes = erases = 0;
    block(0, info, sizeof(info));
}

static void finish(void)
{
    uint8_t empty[128] = {0};
    input[end++] = 4;
    block(0, empty, sizeof(empty));
}

int main(void)
{
    uint32_t n;
    uint8_t bytes[1024];
    memset(bytes, 0x57, sizeof(bytes));
    assert(crc16_ccitt(0, "123456789", 9) == 0x31c3);
    assert(boot_image_length(&n) == DRV_ERR);

    start("131 123456 0");
    block(1, bytes, 128);
    input[end - 1] ^= 1;
    block(2, bytes, 128);
    block(1, bytes, 128);
    block(1, bytes, 128);
    bytes[0] = 0xab;
    block(2, bytes, 1024);
    finish();
    assert(boot_receive() == UPGRADE_COMPLETE);
    const uint8_t replies[] = {'C',6,'C',21,21,6,6,6,6,'C',6};
    assert(sent == sizeof(replies) && !memcmp(output, replies, sent));
    assert(writes == 131 && erases == 1 && slot[0] == 0x57 && slot[128] == 0xab && slot[131] == 0xff);
    assert(boot_image_length(&n) == DRV_OK && n == 131);

    const char * invalid[] = {"", "0", "-1", "1x", "4294967297", "1572353"};
    for (size_t i = 0; i < sizeof(invalid) / sizeof(*invalid); ++i)
    {
        start(invalid[i]);
        assert(boot_receive() == UPGRADE_ABORTED && !erases);
        assert(boot_image_length(&n) == DRV_OK && n == 131);
    }
    start("1");
    input[end++] = 24;
    input[end++] = 24;
    assert(boot_receive() == UPGRADE_ABORTED && !erases);
    start("1");
    block(1, bytes, 128);
    fail_record = 1;
    assert(boot_receive() == UPGRADE_STORAGE_ERROR && !erases);
    assert(boot_image_length(&n) == DRV_OK && n == 131);

    start("129");
    block(1, bytes, 128);
    input[end++] = 4;
    assert(boot_receive() == UPGRADE_ABORTED && boot_image_length(&n) == DRV_ERR);
    start("1");
    block(1, bytes, 128);
    fail_write = 1;
    assert(boot_receive() == UPGRADE_STORAGE_ERROR && boot_image_length(&n) == DRV_ERR);
    fail_write = 0;
    start("1");
    block(1, bytes, 128);
    input[end++] = 4;
    assert(boot_receive() == UPGRADE_ABORTED && boot_image_length(&n) == DRV_ERR);
    start("1");
    block(1, bytes, 128);
    finish();
    fail_record = 2;
    assert(boot_receive() == UPGRADE_STORAGE_ERROR && boot_image_length(&n) == DRV_ERR);

    start("1572352");
    const uint32_t max = BOOT_RAM_END - BOOT_LOAD_ADDRESS;
    block(1, bytes, 128);
    for (uint32_t i = 128, seq = 2; i < max; i += 1024, ++seq)
    {
        memset(bytes, (uint8_t) seq, sizeof(bytes));
        block((uint8_t) seq, bytes, sizeof(bytes));
    }
    finish();
    assert(boot_receive() == UPGRADE_COMPLETE && writes == max);
    assert(boot_image_length(&n) == DRV_OK && n == max);
    for (uint32_t i = 128; i < max; ++i)
        assert(slot[i] == (uint8_t) (2 + (i - 128) / 1024));
    assert(slot[max] == 0xff);
    puts("Boot YMODEM tests passed");
    return 0;
}
