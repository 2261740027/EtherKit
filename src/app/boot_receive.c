#include "boot_upgrade.h"
#include "boot_image.h"
#include "crc16.h"
#include "drv_system.h"
#include "drv_uart.h"
#include <string.h>

enum { SOH = 1, STX = 2, CTRL_C = 3, EOT = 4, ACK = 6, NAK = 21, CAN = 24, REQUEST = 'C' };
enum { BLOCK = 128, LARGE_BLOCK = 1024, RETRIES = 10, START_RETRIES = 60 };
typedef enum { HEADER, DATA, END_BLOCK } phase_t;

/* Sequence, complement, data and big-endian CRC. Keep off the boot stack. */
static uint8_t frame[2 + LARGE_BLOCK + 2];

static bool send_control(uint8_t value)
{
    uint32_t sent;
    return (DRV_OK == drv_uart_write(&value, 1U, &sent)) && (sent == 1U);
}

static upgrade_result_t cancel(upgrade_result_t error)
{
    (void) send_control(CAN);
    (void) send_control(CAN);
    return error;
}

/* Bound the entire wait, including a sender that stalls inside a frame. */
static drv_status_t read_exact(uint8_t * dst, uint32_t size)
{
    for (uint32_t ms = 0U; ms < 1000U; ++ms)
    {
        uint32_t count;
        if (DRV_OK != drv_uart_read(dst, size, &count))
        {
            return DRV_ERR_IO;
        }
        if (count == size)
        {
            return DRV_OK;
        }
        size -= count;
        dst += count;
        drv_system_delay_us(1000U);
    }
    return DRV_ERR_TIMEOUT;
}

static bool parse_length(const uint8_t * data, uint32_t size, uint32_t * length)
{
    const uint8_t * end = data + size;
    const uint8_t * p = memchr(data, 0, size);
    if (!p || (p == data))
    {
        return false;
    }
    uint32_t n = 0U;
    for (++p; p < end; ++p)
    {
        if ((*p == 0U) || (*p == ' '))
        {
            *length = n;
            return boot_image_fits(n);
        }
        if ((*p < '0') || (*p > '9'))
        {
            return false;
        }
        uint32_t digit = (uint32_t) *p - '0';
        if (n > (UINT32_MAX - digit) / 10U)
        {
            return false;
        }
        n = n * 10U + digit;
    }
    return false;
}

static bool valid_frame(uint32_t size)
{
    uint16_t crc = crc16_ccitt(CRC16_INITIAL_CRC, frame + 2, size);
    return ((frame[0] ^ frame[1]) == 0xffU) &&
           (frame[size + 2U] == (uint8_t) (crc >> 8)) &&
           (frame[size + 3U] == (uint8_t) crc);
}

upgrade_result_t boot_receive(void)
{
    phase_t phase = HEADER;
    uint32_t length = 0U;
    uint32_t offset = 0U;
    uint8_t next = 0U;
    uint8_t response = REQUEST;
    unsigned errors = 0U;

    for (;;)
    {
        if (errors >= ((HEADER == phase) ? START_RETRIES : RETRIES))
        {
            return cancel(UPGRADE_ABORTED);
        }
        if ((response != 0U) && !send_control(response))
        {
            return UPGRADE_UART_ERROR;
        }
        uint8_t type;
        drv_status_t status = read_exact(&type, 1U);
        if (DRV_ERR_IO == status)
        {
            return UPGRADE_UART_ERROR;
        }
        ++errors;
        response = ((HEADER == phase) || (END_BLOCK == phase) || (offset == 0U)) ? REQUEST : NAK;
        if (DRV_OK != status)
        {
            continue;
        }
        if (CTRL_C == type)
        {
            return cancel(UPGRADE_ABORTED);
        }
        if (CAN == type)
        {
            uint8_t second;
            if ((DRV_OK == read_exact(&second, 1U)) && (CAN == second))
            {
                (void) send_control(ACK);
                return UPGRADE_ABORTED;
            }
            continue;
        }
        if (EOT == type)
        {
            if ((HEADER == phase) || (offset != length))
            {
                return cancel(UPGRADE_ABORTED);
            }
            /* ACK the first EOT and repeat ACK+C if the sender retries it. */
            phase = END_BLOCK;
            if (!send_control(ACK))
            {
                return UPGRADE_UART_ERROR;
            }
            response = REQUEST;
            continue;
        }
        if ((SOH != type) && (STX != type))
        {
            /* Ignore terminal CR/LF left after the shell command. */
            response = 0U;
            continue;
        }
        uint32_t size = (SOH == type) ? BLOCK : LARGE_BLOCK;
        status = read_exact(frame, size + 4U);
        if (DRV_ERR_IO == status)
        {
            return UPGRADE_UART_ERROR;
        }
        if ((DRV_OK != status) || !valid_frame(size))
        {
            response = NAK;
            continue;
        }

        const uint8_t * data = frame + 2;
        if (END_BLOCK == phase)
        {
            if ((0U != frame[0]) || (0U != data[0]))
            {
                return cancel(UPGRADE_ABORTED);
            }
            if (!boot_image_commit())
            {
                return cancel(UPGRADE_STORAGE_ERROR);
            }
            return send_control(ACK) ? UPGRADE_COMPLETE : UPGRADE_UART_ERROR;
        }
        if (frame[0] != next)
        {
            if ((DATA == phase) && (frame[0] == (uint8_t) (next - 1U)))
            {
                /* Lost ACK. A duplicate header also needs another 'C'. */
                if (!send_control(ACK))
                {
                    return UPGRADE_UART_ERROR;
                }
                response = (offset == 0U) ? REQUEST : 0U;
            }
            else
            {
                response = NAK;
            }
            continue;
        }
        if (HEADER == phase)
        {
            if (!parse_length(data, size, &length))
            {
                return cancel(UPGRADE_ABORTED);
            }
            phase = DATA;
            if (!send_control(ACK))
            {
                return UPGRADE_UART_ERROR;
            }
            response = REQUEST;
        }
        else
        {
            if (offset == length)
            {
                return cancel(UPGRADE_ABORTED);
            }
            if ((0U == offset) && !boot_image_begin(length))
            {
                return cancel(UPGRADE_STORAGE_ERROR);
            }
            if (size > length - offset)
            {
                size = length - offset;
            }
            if (!boot_image_append(data, size))
            {
                return cancel(UPGRADE_STORAGE_ERROR);
            }
            offset += size;
            response = ACK;
        }
        ++next;
        errors = 0U;
    }
}
