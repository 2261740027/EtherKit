#ifndef TEST_HAL_DATA_H_
#define TEST_HAL_DATA_H_

#include <stdbool.h>
#include <stdint.h>

#define BSP_FEATURE_XSPI_DEVICE_0_MIRROR_START_ADDRESS ((uintptr_t) mock_flash)
#define BSP_DELAY_UNITS_MICROSECONDS 0
#define __DSB() ((void) 0)

typedef enum
{
    FSP_SUCCESS,
    FSP_ERR_ALREADY_OPEN,
    FSP_ERR_TEST
} fsp_err_t;

typedef struct
{
    bool write_in_progress;
} spi_flash_status_t;

extern uint8_t mock_flash[0x800000U];
extern int g_qspi0_ctrl;
extern const int g_qspi0_cfg;

fsp_err_t R_XSPI_QSPI_Open(int * ctrl, const int * cfg);
fsp_err_t R_XSPI_QSPI_Close(int * ctrl);
fsp_err_t R_XSPI_QSPI_StatusGet(int * ctrl, spi_flash_status_t * status);
fsp_err_t R_XSPI_QSPI_Write(int * ctrl, const uint8_t * src, uint8_t * dst, uint32_t len);
fsp_err_t R_XSPI_QSPI_Erase(int * ctrl, uint8_t * dst, uint32_t len);
void R_BSP_SoftwareDelay(uint32_t delay, int units);

#endif
