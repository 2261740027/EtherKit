#include "app_main.h"
#include "drv_system.h"
#include "drv_uart.h"
#include "drv_flash.h"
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

    /* UART0 has one consumer. Suspend shell polling before entering recovery. */
    shell_port_init();
    while (1)
    {
        shell_port_poll();
    }
}
