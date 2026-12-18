#include "app_main.h"
#include "drv_system.h"
#include "drv_uart.h"
#include "drv_flash.h"
#include "boot_kvdb.h"
#include "shell_port.h"
#include "boot_config.h"
#include "boot_image.h"
#include "boot_upgrade.h"
#include "flash_layout.h"
#include <string.h>

static void message(const char * text)
{
    uint32_t sent;
    (void) drv_uart_write((const uint8_t *) text, (uint32_t) strlen(text), &sent);
}

void boot_upgrade(void)
{
    uint32_t length;
    drv_status_t status = boot_image_length(&length);
    if ((DRV_OK != status) && (DRV_ERR != status))
    {
        message("Boot KVDB unavailable. Upgrade disabled.\r\n");
        return;
    }
    message("Send one raw app.bin via YMODEM (overwrites A).\r\n");
    do
    {
        upgrade_result_t result = boot_receive();
        if (UPGRADE_COMPLETE == result)
        {
            /* drv_uart_write waits for TX_COMPLETE, including the final ACK. */
            drv_system_reset();
            return;
        }
        if (UPGRADE_UART_ERROR == result)
        {
            message("UART error.\r\n");
            return;
        }
        status = boot_image_length(&length);
        if ((UPGRADE_STORAGE_ERROR == result) || ((DRV_OK != status) && (DRV_ERR != status)))
        {
            message("Flash or KVDB error. Check storage before retrying.\r\n");
            return;
        }
    } while (DRV_ERR == status);
    message("YMODEM aborted. A unchanged.\r\n");
}

static void try_boot(void)
{
    uint32_t length;
    drv_status_t status = boot_image_length(&length);
    if (DRV_ERR == status)
    {
        boot_upgrade();
        return;
    }
    if (DRV_OK != status)
    {
        message("Cannot read boot record.\r\n");
        return;
    }
    message("Boot A in 3 seconds. Press x for shell.\r\n");
    for (uint32_t ms = 0U; ms < BOOT_WINDOW_MS; ++ms)
    {
        uint8_t input[32];
        uint32_t count;
        if ((DRV_OK != drv_uart_read(input, sizeof(input), &count)) || memchr(input, 'x', count))
        {
            return;
        }
        drv_system_delay_us(1000U);
    }
    if ((DRV_OK != drv_flash_read(FLASH_SLOT_A_OFFSET, (void *) (uintptr_t) BOOT_LOAD_ADDRESS, length)) ||
        (DRV_OK != drv_flash_deinit()) || (DRV_OK != drv_uart_deinit()))
    {
        message("Cannot load or hand off A.\r\n");
        return;
    }
    drv_system_jump(BOOT_LOAD_ADDRESS, length, BOOT_ENTRY_THUMB);
}

void app_main(void)
{
    drv_system_enable_interrupts();
    if (DRV_OK != drv_uart_init())
    {
        drv_system_breakpoint();
    }

    /* FlashDB may recover records during mount. Keep this in the manager path. */
    if ((DRV_OK != drv_flash_init()) || (DRV_OK != boot_kvdb_init()))
    {
        message("Flash or Boot KVDB unavailable. Check the last 32 KiB.\r\n");
    }
    else
    {
        try_boot();
    }

    /* UART0 has one consumer. Suspend shell polling before entering recovery. */
    shell_port_init();
    while (1)
    {
        shell_port_poll();
    }
}
