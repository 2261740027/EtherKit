#ifndef MCUBOOT_LOGGING_H_
#define MCUBOOT_LOGGING_H_

/* Logging disabled by default; define MCUBOOT_HAVE_LOGGING and hook to UART0 when needed. */
#define MCUBOOT_LOG_LEVEL_OFF      0
#define MCUBOOT_LOG_LEVEL_ERROR    1
#define MCUBOOT_LOG_LEVEL_WARNING  2
#define MCUBOOT_LOG_LEVEL_INFO     3
#define MCUBOOT_LOG_LEVEL_DEBUG    4

#ifndef MCUBOOT_LOG_LEVEL
#define MCUBOOT_LOG_LEVEL          MCUBOOT_LOG_LEVEL_OFF
#endif

#define MCUBOOT_LOG_MODULE_DECLARE(domain)
#define MCUBOOT_LOG_MODULE_REGISTER(domain)

#define MCUBOOT_LOG_ERR(...)       do { } while (0)
#define MCUBOOT_LOG_WRN(...)       do { } while (0)
#define MCUBOOT_LOG_INF(...)       do { } while (0)
#define MCUBOOT_LOG_DBG(...)       do { } while (0)
#define MCUBOOT_LOG_SIM(...)       do { } while (0)

#endif /* MCUBOOT_LOGGING_H_ */
