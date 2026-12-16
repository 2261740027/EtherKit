set(MCUBOOT_ROOT_DIR      "${CMAKE_CURRENT_LIST_DIR}/mcuboot")
set(MCUBOOT_PORT_DIR      "${CMAKE_CURRENT_LIST_DIR}/mcuboot_port")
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

set(MCUBOOT_PORT_SOURCES
    "${MCUBOOT_PORT_DIR}/mcuboot_flash_port.c"
    "${MCUBOOT_PORT_DIR}/mcuboot_serial_port.c"
)

add_library(mcuboot_bootutil STATIC
    ${MCUBOOT_THIRD_PARTY_SOURCES}
    ${MCUBOOT_PORT_SOURCES}
)

# Inherit FSP/RASC target C flags; suppress warnings only on third-party MCUboot sources
target_compile_options(mcuboot_bootutil PRIVATE ${RASC_CMAKE_C_FLAGS})
target_compile_definitions(mcuboot_bootutil PRIVATE ${RASC_CMAKE_DEFINITIONS})
set_source_files_properties(${MCUBOOT_THIRD_PARTY_SOURCES} PROPERTIES COMPILE_OPTIONS "-w")

target_include_directories(mcuboot_bootutil
    PUBLIC
        "${MCUBOOT_PORT_DIR}/include"
        "${MCUBOOT_BOOTUTIL_DIR}/include"
        "${MCUBOOT_SERIAL_DIR}/include"
    PRIVATE
        "${MCUBOOT_BOOTUTIL_DIR}/src"
        "${MCUBOOT_SERIAL_DIR}"
        "${MCUBOOT_SERIAL_DIR}/src"
        "${MCUBOOT_ZCBOR_DIR}/include"
        "${MCUBOOT_TINYCRYPT_DIR}/include"
        "${CMAKE_SOURCE_DIR}/rz_cfg/fsp_cfg/bsp"
        "${CMAKE_SOURCE_DIR}/rz_cfg/fsp_cfg"
        "${CMAKE_SOURCE_DIR}/rz_cfg/driver"
        "${CMAKE_SOURCE_DIR}/rz_gen"
        "${CMAKE_SOURCE_DIR}/rz/fsp/inc"
        "${CMAKE_SOURCE_DIR}/rz/fsp/inc/api"
        "${CMAKE_SOURCE_DIR}/rz/fsp/inc/instances"
        "${CMAKE_SOURCE_DIR}/rz/arm/CMSIS_6/CMSIS/Core/Include"
)
