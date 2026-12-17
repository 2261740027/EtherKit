add_library(base64 STATIC base64.c)
target_include_directories(base64 PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(base64 PRIVATE etherkit_flags)
