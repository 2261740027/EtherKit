add_library(boot_kvdb STATIC boot_kvdb.c)
target_include_directories(boot_kvdb PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(boot_kvdb PRIVATE etherkit_flags flashdb drv_flash PUBLIC drv_common)
