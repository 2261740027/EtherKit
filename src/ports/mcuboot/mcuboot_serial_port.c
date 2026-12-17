#include "mcuboot_serial_port.h"
#include "drv_uart.h"
#include "drv_system.h"
#include "hal/hal_system.h"
#include "os/os.h"
#include "os/os_cputime.h"

#include <stddef.h>

static int mcuboot_uart0_read(char * str, int cnt, int * newline)
{
    int read_len = 0;

    if (NULL != newline)
    {
        *newline = 0;
    }

    if ((NULL == str) || (cnt <= 0))
    {
        return 0;
    }

    while (read_len < (cnt - 1))
    {
        uint8_t byte;
        uint32_t received;
        if ((DRV_OK != drv_uart_read(&byte, 1U, &received)) || (1U != received))
        {
            break;
        }

        char ch = (char) byte;

        if ('\n' == ch)
        {
            if (NULL != newline)
            {
                *newline = 1;
            }
            break;
        }

        if ('\r' == ch)
        {
            continue;
        }

        str[read_len++] = ch;
    }

    str[read_len] = '\0';
    return read_len;
}

static void mcuboot_uart0_write(const char * ptr, int cnt)
{
    if ((NULL == ptr) || (cnt <= 0))
    {
        return;
    }

    uint32_t sent;
    (void) drv_uart_write((const uint8_t *) ptr, (uint32_t) cnt, &sent);
}

const struct boot_uart_funcs g_mcuboot_uart_funcs =
{
    .read  = mcuboot_uart0_read,
    .write = mcuboot_uart0_write,
};

void os_cputime_delay_usecs(uint32_t usecs)
{
    drv_system_delay_us(usecs);
}

void hal_system_reset(void)
{
    drv_system_reset();
}

/* Flash-backed slots need no additional setup for MCUBOOT_RAM_LOAD. */
void boot_set_image_data_in_nvm(void)
{
}
