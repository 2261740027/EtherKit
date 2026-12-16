#ifndef MCUBOOT_PORT_BASE64_H_
#define MCUBOOT_PORT_BASE64_H_

#include <stdint.h>
#include <stddef.h>

#define BASE64_ENCODE_SIZE(in_size)    ((((((in_size) - 1U) / 3U) * 4U) + 4U) + 1U)

int base64_encode(const void * data, unsigned int len, char * out, uint8_t term);
int base64_decode(const char * src, void * dst);
int base64_decode_len(const char * str);

#endif
