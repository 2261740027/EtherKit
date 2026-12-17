add_library(mcuboot_port STATIC mcuboot_flash_port.c mcuboot_serial_port.c)
target_link_libraries(mcuboot_port
    PUBLIC mcuboot_headers
    PRIVATE etherkit_flags drv_flash drv_uart drv_system)

# The boot library calls the port hooks, so resolve its archive first.
add_library(mcuboot INTERFACE)
target_link_libraries(mcuboot INTERFACE mcuboot_bootutil mcuboot_port)
