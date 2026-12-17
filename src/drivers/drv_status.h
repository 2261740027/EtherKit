#ifndef DRV_STATUS_H_
#define DRV_STATUS_H_

typedef enum
{
    DRV_OK            =  0,
    DRV_ERR           = -1,
    DRV_ERR_PARAM     = -2,
    DRV_ERR_TIMEOUT   = -3,
    DRV_ERR_BUSY      = -4,
    DRV_ERR_NOT_INIT  = -5,
    DRV_ERR_IO        = -6,
    DRV_ERR_PROTECTED = -7
} drv_status_t;

#endif /* DRV_STATUS_H_ */
