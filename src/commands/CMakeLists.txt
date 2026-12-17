add_library(commands OBJECT cmd_system.c)
target_link_libraries(commands PRIVATE etherkit_flags letter_shell)
