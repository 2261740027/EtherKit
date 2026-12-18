#ifndef BOOT_IMAGE_H_
#define BOOT_IMAGE_H_

#include "drv_status.h"
#include <stdbool.h>
#include <stdint.h>

bool boot_image_fits(uint32_t length);
/* DRV_ERR means recovery required. Other errors must stop the upgrade. */
drv_status_t boot_image_length(uint32_t * length);
bool boot_image_begin(uint32_t length);
bool boot_image_append(const uint8_t * data, uint32_t length);
bool boot_image_commit(void);

#endif
