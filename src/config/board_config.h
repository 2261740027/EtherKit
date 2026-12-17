#ifndef BOARD_CONFIG_H_
#define BOARD_CONFIG_H_

/* UART0 is configured by FSP. RX reserves one byte to distinguish full from empty. */
#define UART_RX_SIZE       (2048U)
#define UART_TX_SIZE       (128U)
#define UART_TX_POLL_US    (100U)
#define UART_TX_MAX_POLLS  (10000U)

/* No watchdog configured on this board. */
#define BOARD_WATCHDOG_FEED() do { } while (0)

#endif /* BOARD_CONFIG_H_ */
