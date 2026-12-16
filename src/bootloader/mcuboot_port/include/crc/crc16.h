#ifndef MCUBOOT_PORT_CRC16_H_
#define MCUBOOT_PORT_CRC16_H_

#include <stdint.h>
#include <stddef.h>

#define CRC16_INITIAL_CRC    (0U)

uint16_t crc16_ccitt(uint16_t crc, const void * buf, size_t len);

#endif
