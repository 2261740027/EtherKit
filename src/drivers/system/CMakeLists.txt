add_library(drv_system STATIC drv_system.c)
target_include_directories(drv_system PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(drv_system PRIVATE etherkit_flags etherkit_fsp)
