add_library(drv_common INTERFACE)
target_include_directories(drv_common INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")

add_subdirectory(flash)
add_subdirectory(uart)
add_subdirectory(system)
