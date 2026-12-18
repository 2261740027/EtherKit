add_library(commands OBJECT cmd_system.c cmd_kvdb.c)
target_link_libraries(commands PRIVATE etherkit_flags letter_shell boot_kvdb app)
