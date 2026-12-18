#ifndef DRV_SYSTEM_H_
#define DRV_SYSTEM_H_

#include <stdint.h>

void drv_system_enable_interrupts(void);
void drv_system_delay_us(uint32_t usecs);
void drv_system_reset(void);
void drv_system_jump(uint32_t address, uint32_t length, uint32_t thumb);
void drv_system_breakpoint(void);

#endif /* DRV_SYSTEM_H_ */
