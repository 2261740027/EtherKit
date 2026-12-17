#include "drv_system.h"
#include "hal_data.h"

void drv_system_enable_interrupts(void)
{
    __asm volatile ("cpsie i" ::: "memory");
}

void drv_system_delay_us(uint32_t usecs)
{
    R_BSP_SoftwareDelay(usecs, BSP_DELAY_UNITS_MICROSECONDS);
}

void drv_system_reset(void)
{
    R_BSP_SystemReset();
    while (1)
    {
        __asm volatile ("wfi");
    }
}

void drv_system_breakpoint(void)
{
    __BKPT(0);
}
