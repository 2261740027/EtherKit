#ifndef ETHERKIT_BOOT_CONFIG_H_
#define ETHERKIT_BOOT_CONFIG_H_

/* The application BIN starts with executable code, not a vector pointer. */
#define BOOT_LOAD_ADDRESS  (0x10000200U)
#define BOOT_RAM_END       (0x10180000U)
#define BOOT_ENTRY_THUMB   (1U)
#define BOOT_WINDOW_MS     (3000U)

#endif
