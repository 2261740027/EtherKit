#ifndef MCUBOOT_PORT_OS_ENDIAN_H_
#define MCUBOOT_PORT_OS_ENDIAN_H_

#include <stdint.h>

static inline uint16_t htons(uint16_t x)
{
    return (uint16_t) (((x & 0x00FFU) << 8) | ((x & 0xFF00U) >> 8));
}

static inline uint16_t ntohs(uint16_t x)
{
    return htons(x);
}

static inline uint32_t htonl(uint32_t x)
{
    return ((x & 0x000000FFUL) << 24) |
           ((x & 0x0000FF00UL) << 8)  |
           ((x & 0x00FF0000UL) >> 8)  |
           ((x & 0xFF000000UL) >> 24);
}

static inline uint32_t ntohl(uint32_t x)
{
    return htonl(x);
}

#endif
