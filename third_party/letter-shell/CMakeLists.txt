add_library(letter_shell STATIC src/shell.c src/shell_ext.c)
target_link_libraries(letter_shell PRIVATE etherkit_flags)
target_include_directories(letter_shell PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${PROJECT_SOURCE_DIR}/src/ports/letter_shell")

# Apply after the shared RASC flags, only on upstream implementation files.
if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    set_property(SOURCE src/shell.c src/shell_ext.c APPEND PROPERTY COMPILE_OPTIONS
        -Wno-conversion -Wno-sign-conversion -Wno-missing-declarations)
endif()
