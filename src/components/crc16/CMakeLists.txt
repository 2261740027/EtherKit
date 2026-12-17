add_library(crc16 STATIC crc16.c)
target_include_directories(crc16 PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(crc16 PRIVATE etherkit_flags)
