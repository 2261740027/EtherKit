add_library(drv_uart STATIC drv_uart.c)
target_include_directories(drv_uart PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(drv_uart PRIVATE etherkit_flags etherkit_fsp etherkit_config ringbuffer PUBLIC drv_common)
