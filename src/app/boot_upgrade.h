#ifndef BOOT_UPGRADE_H_
#define BOOT_UPGRADE_H_

typedef enum
{
    UPGRADE_COMPLETE,
    UPGRADE_ABORTED,
    UPGRADE_STORAGE_ERROR,
    UPGRADE_UART_ERROR
} upgrade_result_t;

/* Takes exclusive ownership of UART0 for a single YMODEM file. */
upgrade_result_t boot_receive(void);
void boot_upgrade(void);

#endif
