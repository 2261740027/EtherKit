#ifndef MCUBOOT_SERIAL_PORT_H_
#define MCUBOOT_SERIAL_PORT_H_

#include "boot_serial/boot_serial.h"
#include "r_uart_api.h"

extern const struct boot_uart_funcs g_mcuboot_uart_funcs;

void mcuboot_uart0_callback_handler(uart_callback_args_t * p_args);

#endif /* MCUBOOT_SERIAL_PORT_H_ */
