add_library(shell_port STATIC shell_port.c)
target_include_directories(shell_port PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(shell_port PRIVATE etherkit_flags letter_shell drv_uart etherkit_config)
