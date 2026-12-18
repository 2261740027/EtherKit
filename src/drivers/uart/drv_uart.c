#include "drv_uart.h"
#include "board_config.h"
#include "ringbuffer.h"
#include "hal_data.h"

#include <string.h>

static ringbuffer_t g_rx;
static uint8_t g_rx_buffer[UART_RX_SIZE];
static bool g_initialized;
static volatile bool g_tx_done = true;

/* FSP sends asynchronously. Keep the source alive even if the caller times out;
 * it must not point at a shell formatter's stack or an editable command line. */
static uint8_t g_tx_buffer[UART_TX_SIZE];

drv_status_t drv_uart_init(void)
{
    if (g_initialized)
    {
        return DRV_OK;
    }

    if (!ringbuffer_init(&g_rx, g_rx_buffer, sizeof(g_rx_buffer)))
    {
        return DRV_ERR_PARAM;
    }

    if (FSP_SUCCESS != R_SCI_UART_Open(&g_uart0_ctrl, &g_uart0_cfg))
    {
        return DRV_ERR_IO;
    }

    g_initialized = true;
    return DRV_OK;
}

drv_status_t drv_uart_deinit(void)
{
    if (!g_tx_done)
    {
        return DRV_ERR_BUSY;
    }
    if (g_initialized && (FSP_SUCCESS != R_SCI_UART_Close(&g_uart0_ctrl)))
    {
        return DRV_ERR_IO;
    }
    g_initialized = false;
    return DRV_OK;
}

/* Registered in configuration.xml and declared in the generated hal_data.h. */
void user_uart0_callback(uart_callback_args_t * args)
{
    if (NULL == args)
    {
        return;
    }

    if (UART_EVENT_RX_CHAR == args->event)
    {
        (void) ringbuffer_push(&g_rx, (uint8_t) args->data);
    }
    else if (UART_EVENT_TX_COMPLETE == args->event)
    {
        g_tx_done = true;
    }
}

drv_status_t drv_uart_read(uint8_t * data, uint32_t len, uint32_t * received)
{
    if (NULL == received)
    {
        return DRV_ERR_PARAM;
    }
    *received = 0U;
    if (NULL == data)
    {
        return DRV_ERR_PARAM;
    }
    if (!g_initialized)
    {
        return DRV_ERR_NOT_INIT;
    }

    while ((*received < len) && ringbuffer_pop(&g_rx, &data[*received]))
    {
        (*received)++;
    }
    return DRV_OK;
}

drv_status_t drv_uart_write(const uint8_t * data, uint32_t len, uint32_t * sent)
{
    if (NULL == sent)
    {
        return DRV_ERR_PARAM;
    }
    *sent = 0U;
    if (NULL == data)
    {
        return DRV_ERR_PARAM;
    }
    if (!g_initialized)
    {
        return DRV_ERR_NOT_INIT;
    }

    while (*sent < len)
    {
        /* After a timeout, do not reuse a buffer still being read by the ISR. */
        if (!g_tx_done)
        {
            return DRV_ERR_BUSY;
        }

        uint32_t chunk = len - *sent;
        if (chunk > UART_TX_SIZE)
        {
            chunk = UART_TX_SIZE;
        }

        memcpy(g_tx_buffer, data + *sent, chunk);
        g_tx_done = false;
        fsp_err_t err = R_SCI_UART_Write(&g_uart0_ctrl, g_tx_buffer, chunk);
        if (FSP_SUCCESS != err)
        {
            g_tx_done = true;
            return DRV_ERR_IO;
        }

        uint32_t polls = 0U;
        while (!g_tx_done)
        {
            if (polls >= UART_TX_MAX_POLLS)
            {
                return DRV_ERR_TIMEOUT;
            }

            R_BSP_SoftwareDelay(UART_TX_POLL_US, BSP_DELAY_UNITS_MICROSECONDS);
            polls++;
        }

        *sent += chunk;
    }

    return DRV_OK;
}
