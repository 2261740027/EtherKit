set(MCUBOOT_ROOT_DIR      "${CMAKE_CURRENT_LIST_DIR}/mcuboot")
set(MCUBOOT_BOOTUTIL_DIR  "${MCUBOOT_ROOT_DIR}/boot/bootutil")
set(MCUBOOT_SERIAL_DIR    "${MCUBOOT_ROOT_DIR}/boot/boot_serial")
set(MCUBOOT_ZCBOR_DIR     "${MCUBOOT_ROOT_DIR}/boot/zcbor")
set(MCUBOOT_TINYCRYPT_DIR "${MCUBOOT_ROOT_DIR}/ext/tinycrypt/lib")

set(MCUBOOT_THIRD_PARTY_SOURCES
    "${MCUBOOT_BOOTUTIL_DIR}/src/boot_record.c"
    "${MCUBOOT_BOOTUTIL_DIR}/src/bootutil_area.c"
    "${MCUBOOT_BOOTUTIL_DIR}/src/bootutil_find_key.c"
    "${MCUBOOT_BOOTUTIL_DIR}/src/bootutil_img_hash.c"
    "${MCUBOOT_BOOTUTIL_DIR}/src/bootutil_img_security_cnt.c"
    "${MCUBOOT_BOOTUTIL_DIR}/src/bootutil_loader.c"
    "${MCUBOOT_BOOTUTIL_DIR}/src/bootutil_misc.c"
    "${MCUBOOT_BOOTUTIL_DIR}/src/bootutil_public.c"
    "${MCUBOOT_BOOTUTIL_DIR}/src/caps.c"
    "${MCUBOOT_BOOTUTIL_DIR}/src/encrypted.c"
    "${MCUBOOT_BOOTUTIL_DIR}/src/fault_injection_hardening.c"
    "${MCUBOOT_BOOTUTIL_DIR}/src/image_ecdsa.c"
    "${MCUBOOT_BOOTUTIL_DIR}/src/image_ed25519.c"
    "${MCUBOOT_BOOTUTIL_DIR}/src/image_rsa.c"
    "${MCUBOOT_BOOTUTIL_DIR}/src/image_validate.c"
    "${MCUBOOT_BOOTUTIL_DIR}/src/loader.c"
    "${MCUBOOT_BOOTUTIL_DIR}/src/ram_load.c"
    "${MCUBOOT_BOOTUTIL_DIR}/src/swap_misc.c"
    "${MCUBOOT_BOOTUTIL_DIR}/src/swap_move.c"
    "${MCUBOOT_BOOTUTIL_DIR}/src/swap_scratch.c"
    "${MCUBOOT_BOOTUTIL_DIR}/src/tlv.c"
    "${MCUBOOT_SERIAL_DIR}/src/boot_serial.c"
    "${MCUBOOT_SERIAL_DIR}/src/zcbor_bulk.c"
    "${MCUBOOT_ZCBOR_DIR}/src/zcbor_common.c"
    "${MCUBOOT_ZCBOR_DIR}/src/zcbor_decode.c"
    "${MCUBOOT_ZCBOR_DIR}/src/zcbor_encode.c"
    "${MCUBOOT_TINYCRYPT_DIR}/source/sha256.c"
    "${MCUBOOT_TINYCRYPT_DIR}/source/utils.c"
)

if(NOT EXISTS "${MCUBOOT_BOOTUTIL_DIR}/src/loader.c")
    message(FATAL_ERROR "Initialize MCUboot: git submodule update --init --recursive")
endif()

# Both the upstream library and its adapters need these declarations.
add_library(mcuboot_headers INTERFACE)
target_include_directories(mcuboot_headers INTERFACE
    "${PROJECT_SOURCE_DIR}/src/ports/mcuboot/include"
    "${MCUBOOT_BOOTUTIL_DIR}/include"
    "${MCUBOOT_SERIAL_DIR}/include")
target_link_libraries(mcuboot_headers INTERFACE etherkit_config)

add_library(mcuboot_bootutil STATIC ${MCUBOOT_THIRD_PARTY_SOURCES})
target_link_libraries(mcuboot_bootutil PUBLIC mcuboot_headers PRIVATE etherkit_flags base64 crc16)
target_include_directories(mcuboot_bootutil PRIVATE
    "${MCUBOOT_BOOTUTIL_DIR}/src"
    "${MCUBOOT_SERIAL_DIR}"
    "${MCUBOOT_SERIAL_DIR}/src"
    "${MCUBOOT_ZCBOR_DIR}/include"
    "${MCUBOOT_TINYCRYPT_DIR}/include")

add_subdirectory(letter-shell)
add_subdirectory(flashdb)

if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    target_compile_options(mcuboot_bootutil PRIVATE -w)
endif()
