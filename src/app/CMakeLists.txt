add_library(app STATIC app_main.c)
target_include_directories(app PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(app PRIVATE etherkit_flags drv_system drv_uart drv_flash boot_kvdb shell_port)
