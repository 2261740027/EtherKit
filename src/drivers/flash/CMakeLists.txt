add_library(drv_flash STATIC drv_flash.c)
target_include_directories(drv_flash PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(drv_flash PRIVATE etherkit_flags etherkit_fsp etherkit_config PUBLIC drv_common)
