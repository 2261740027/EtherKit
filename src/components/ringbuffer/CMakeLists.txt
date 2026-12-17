add_library(ringbuffer STATIC ringbuffer.c)
target_include_directories(ringbuffer PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(ringbuffer PRIVATE etherkit_flags)
