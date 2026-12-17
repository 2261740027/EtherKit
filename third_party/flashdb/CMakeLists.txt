add_library(flashdb OBJECT
    src/fdb.c
    src/fdb_kvdb.c
    src/fdb_utils.c
    port/fal/src/fal.c
    port/fal/src/fal_flash.c
    port/fal/src/fal_partition.c)
target_include_directories(flashdb PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/inc"
    "${CMAKE_CURRENT_SOURCE_DIR}/port/fal/inc"
    "${PROJECT_SOURCE_DIR}/src/ports/flashdb/config")
target_link_libraries(flashdb PUBLIC etherkit_config PRIVATE etherkit_flags)

# Keep the generated warning policy on the EtherKit port.
if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    target_compile_options(flashdb PRIVATE -w)
endif()
