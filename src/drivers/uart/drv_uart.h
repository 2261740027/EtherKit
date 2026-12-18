#ifndef DRV_UART_H_
#define DRV_UART_H_

#include "drv_status.h"
#include <stdint.h>

/* One foreground consumer at a time. Reads do not block. Writes wait up to
 * one second per chunk. Counts report completed bytes even on failure; the
 * final chunk may still be in flight after a timeout. */
drv_status_t drv_uart_init(void);
drv_status_t drv_uart_deinit(void);
drv_status_t drv_uart_read(uint8_t * data, uint32_t len, uint32_t * received);
drv_status_t drv_uart_write(const uint8_t * data, uint32_t len, uint32_t * sent);

#endif /* DRV_UART_H_ */
