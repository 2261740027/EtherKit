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

void drv_system_jump(uint32_t address, uint32_t length, uint32_t thumb)
{
    __asm volatile ("cpsid if" ::: "memory");
    /* The bundled FSP range loop may invalidate only the first I-cache line. */
    R_BSP_CacheCleanRange(address, length);
    __DSB();
    __set_ICIALLU(0U);
    __DSB();
    __ISB();
    void (*entry)(void) = (void (*)(void)) (uintptr_t) (address | thumb);
    entry();
    drv_system_reset();
}
