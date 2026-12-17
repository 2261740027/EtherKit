#include "shell_port.h"
#include "shell.h"
#include "drv_uart.h"
#include "app_config.h"

#include <limits.h>
#include <stdbool.h>
#include <stddef.h>

static Shell g_shell;
/* letter-shell divides this storage among the current line and history. */
static char g_shell_buffer[SHELL_LINE_SIZE * (SHELL_HISTORY_MAX_NUMBER + 1U)];
static bool g_initialized;
static bool g_previous_cr;

static short shell_uart_read(char * data, unsigned short len)
{
    if ((NULL == data) || (0U == len))
    {
        return 0;
    }

    uint8_t byte;
    uint32_t received;
    while ((DRV_OK == drv_uart_read(&byte, 1U, &received)) && (1U == received))
    {
        /* Accept CR, LF and CRLF without executing CRLF twice. Leave the
         * shared raw transport unchanged for MCUboot's binary protocol. */
        bool skip = g_previous_cr && ('\n' == byte);
        g_previous_cr = ('\r' == byte);
        if (!skip)
        {
            data[0] = (char) byte;
            return 1;
        }
    }

    return 0;
}

static short shell_uart_write(char * data, unsigned short len)
{
    if (len > (unsigned short) SHRT_MAX)
    {
        return 0;
    }

    uint32_t sent;
    drv_status_t status = drv_uart_write((const uint8_t *) data, len, &sent);
    return (short) ((DRV_OK == status) ? sent : 0U);
}

void shell_port_init(void)
{
    if (!g_initialized)
    {
        g_shell.read = shell_uart_read;
        g_shell.write = shell_uart_write;
        shellInit(&g_shell, g_shell_buffer, (unsigned short) sizeof(g_shell_buffer));
        g_initialized = true;
    }
}

void shell_port_poll(void)
{
    if (!g_initialized)
    {
        return;
    }

    /* Bound the amount of work per main-loop pass, even during a paste. */
    for (uint32_t i = 0U; i < SHELL_POLL_BUDGET; i++)
    {
        char data;
        if (1 != shell_uart_read(&data, 1U))
        {
            break;
        }

        shellHandler(&g_shell, data);
    }
}
