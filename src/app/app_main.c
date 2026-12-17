#include "app_main.h"
#include "drv_system.h"
#include "drv_uart.h"
#include "drv_flash.h"
#include "boot_kvdb.h"
#include "shell_port.h"

void app_main(void)
{
    drv_system_enable_interrupts();
    if (DRV_OK != drv_uart_init())
    {
        drv_system_breakpoint();
    }

    if (DRV_OK != drv_flash_init())
    {
        drv_system_breakpoint();
    }

    /* FlashDB may recover records during mount. Keep this in the manager path. */
    if (DRV_OK != boot_kvdb_init())
    {
        static const uint8_t message[] = "Boot KVDB unavailable. Check the last 32 KiB of flash.\r\n";
        uint32_t sent;
        (void) drv_uart_write(message, sizeof(message) - 1U, &sent);
    }

    /* UART0 has one consumer. Suspend shell polling before entering recovery. */
    shell_port_init();
    while (1)
    {
        shell_port_poll();
    }
}
