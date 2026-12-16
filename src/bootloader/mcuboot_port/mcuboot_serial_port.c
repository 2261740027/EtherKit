#include "mcuboot_serial_port.h"
#include "hal_data.h"
#include "hal/hal_system.h"
#include "os/os_cputime.h"
#include "crc/crc16.h"
#include "base64/base64.h"

#include <string.h>

/* Ring buffer for UART0 RX (power of 2 for fast wrap-around) */
#define MCUBOOT_UART0_RX_BUF_SIZE    (2048U)
#define MCUBOOT_UART0_RX_BUF_MASK    (MCUBOOT_UART0_RX_BUF_SIZE - 1U)

/* TX blocking wait timeout (1000 ms, polled in 100 us steps) */
#define MCUBOOT_UART0_TX_POLL_US     (100U)
#define MCUBOOT_UART0_TX_TIMEOUT_MS  (1000U)
#define MCUBOOT_UART0_TX_MAX_POLLS   ((MCUBOOT_UART0_TX_TIMEOUT_MS * 1000U) / MCUBOOT_UART0_TX_POLL_US)

static volatile uint8_t  g_uart0_rx_buf[MCUBOOT_UART0_RX_BUF_SIZE];
static volatile uint32_t g_uart0_rx_head = 0U;
static volatile uint32_t g_uart0_rx_tail = 0U;
static volatile bool     g_uart0_tx_done = true;

void mcuboot_uart0_callback_handler(uart_callback_args_t * p_args)
{
    if (NULL == p_args)
    {
        return;
    }

    switch (p_args->event)
    {
        case UART_EVENT_RX_CHAR:
        {
            uint32_t next_head = (g_uart0_rx_head + 1U) & MCUBOOT_UART0_RX_BUF_MASK;
            if (next_head != g_uart0_rx_tail)
            {
                g_uart0_rx_buf[g_uart0_rx_head] = (uint8_t) p_args->data;
                g_uart0_rx_head                 = next_head;
            }
            break;
        }

        case UART_EVENT_TX_COMPLETE:
        {
            g_uart0_tx_done = true;
            break;
        }

        default:
        {
            break;
        }
    }
}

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

    while ((read_len < (cnt - 1)) && (g_uart0_rx_tail != g_uart0_rx_head))
    {
        char ch = (char) g_uart0_rx_buf[g_uart0_rx_tail];
        g_uart0_rx_tail = (g_uart0_rx_tail + 1U) & MCUBOOT_UART0_RX_BUF_MASK;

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

    g_uart0_tx_done = false;
    fsp_err_t err = R_SCI_UART_Write(&g_uart0_ctrl, (uint8_t const *) ptr, (uint32_t) cnt);
    if (FSP_SUCCESS != err)
    {
        g_uart0_tx_done = true;
        return;
    }

    uint32_t polls = 0U;
    while (!g_uart0_tx_done)
    {
        if (polls >= MCUBOOT_UART0_TX_MAX_POLLS)
        {
            g_uart0_tx_done = true;
            break;
        }
        R_BSP_SoftwareDelay(MCUBOOT_UART0_TX_POLL_US, BSP_DELAY_UNITS_MICROSECONDS);
        polls++;
    }
}

const struct boot_uart_funcs g_mcuboot_uart_funcs =
{
    .read  = mcuboot_uart0_read,
    .write = mcuboot_uart0_write,
};

void os_cputime_delay_usecs(uint32_t usecs)
{
    R_BSP_SoftwareDelay(usecs, BSP_DELAY_UNITS_MICROSECONDS);
}

void hal_system_reset(void)
{
    R_BSP_SystemReset();
    while (1)
    {
        __asm volatile ("wfi");
    }
}

/* Satisfies boot_serial_start() when MCUBOOT_RAM_LOAD is enabled with Flash-backed slots */
void boot_set_image_data_in_nvm(void);
void boot_set_image_data_in_nvm(void)
{
}

uint16_t crc16_ccitt(uint16_t crc, const void * buf, size_t len)
{
    const uint8_t * data = (const uint8_t *) buf;

    for (size_t i = 0U; i < len; i++)
    {
        crc ^= (uint16_t) ((uint16_t) data[i] << 8);
        for (uint8_t bit = 0U; bit < 8U; bit++)
        {
            if (0U != (crc & 0x8000U))
            {
                crc = (uint16_t) ((crc << 1) ^ 0x1021U);
            }
            else
            {
                crc = (uint16_t) (crc << 1);
            }
        }
    }

    return crc;
}

static const char g_b64_enc_table[65] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

static int b64_dec_val(char c)
{
    if ((c >= 'A') && (c <= 'Z')) { return c - 'A'; }
    if ((c >= 'a') && (c <= 'z')) { return c - 'a' + 26; }
    if ((c >= '0') && (c <= '9')) { return c - '0' + 52; }
    if ('+' == c)                 { return 62; }
    if ('/' == c)                 { return 63; }
    return -1;
}

int base64_encode(const void * data, unsigned int len, char * out, uint8_t term)
{
    const uint8_t * src = (const uint8_t *) data;
    unsigned int    i   = 0U;
    unsigned int    o   = 0U;

    while (i < len)
    {
        uint32_t a = src[i++];
        uint32_t b = (i < len) ? src[i++] : 0U;
        uint32_t c = (i < len) ? src[i++] : 0U;

        uint32_t triple = (a << 16) | (b << 8) | c;

        out[o++] = g_b64_enc_table[(triple >> 18) & 0x3FU];
        out[o++] = g_b64_enc_table[(triple >> 12) & 0x3FU];
        out[o++] = ((i > len) && ((len % 3U) == 1U)) ? '=' : g_b64_enc_table[(triple >> 6) & 0x3FU];
        out[o++] = (i > len) ? '=' : g_b64_enc_table[triple & 0x3FU];
    }

    if (0U != term)
    {
        out[o] = '\0';
    }

    return (int) o;
}

int base64_decode_len(const char * str)
{
    size_t len = strlen(str);
    size_t pad = 0U;

    if ((len >= 1U) && ('=' == str[len - 1U])) { pad++; }
    if ((len >= 2U) && ('=' == str[len - 2U])) { pad++; }

    return (int) (((len / 4U) * 3U) - pad);
}

int base64_decode(const char * src, void * dst)
{
    uint8_t * out = (uint8_t *) dst;
    size_t    len = strlen(src);
    size_t    i   = 0U;
    size_t    o   = 0U;

    if (0U != (len % 4U))
    {
        return -1;
    }

    while (i < len)
    {
        int v0 = b64_dec_val(src[i]);
        int v1 = b64_dec_val(src[i + 1U]);
        int v2 = ('=' == src[i + 2U]) ? 0 : b64_dec_val(src[i + 2U]);
        int v3 = ('=' == src[i + 3U]) ? 0 : b64_dec_val(src[i + 3U]);

        if ((v0 < 0) || (v1 < 0) || (v2 < 0) || (v3 < 0))
        {
            return -1;
        }

        uint32_t triple = ((uint32_t) v0 << 18) |
                          ((uint32_t) v1 << 12) |
                          ((uint32_t) v2 << 6)  |
                          (uint32_t) v3;

        out[o++] = (uint8_t) ((triple >> 16) & 0xFFU);
        if ('=' != src[i + 2U])
        {
            out[o++] = (uint8_t) ((triple >> 8) & 0xFFU);
        }
        if ('=' != src[i + 3U])
        {
            out[o++] = (uint8_t) (triple & 0xFFU);
        }

        i += 4U;
    }

    return (int) o;
}
