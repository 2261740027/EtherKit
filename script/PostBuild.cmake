if(DEFINED CMAKE_OBJCOPY AND EXISTS "${CMAKE_OBJCOPY}")
    set(GENERATE_BINARY_TOOL "${CMAKE_OBJCOPY}")
elseif(DEFINED CMAKE_IAR_ELFTOOL AND EXISTS "${CMAKE_IAR_ELFTOOL}")
    set(GENERATE_BINARY_TOOL "${CMAKE_IAR_ELFTOOL}")
else()
    message(FATAL_ERROR "GENERATE_BINARY_TOOL not found")
endif()

if(DEFINED AARCH64_OBJCOPY AND NOT "${AARCH64_OBJCOPY}" STREQUAL "")
    set(GENERATE_AARCH64_BINARY_TOOL "${AARCH64_OBJCOPY}")
else()
    set(GENERATE_AARCH64_BINARY_TOOL "__EMPTY__")
endif()

add_custom_command(
    TARGET ${PROJECT_NAME}.elf
    POST_BUILD

    COMMAND ${CMAKE_COMMAND} -E echo "PostBuild.cmake started"

    COMMAND
        sh
        "${CMAKE_CURRENT_SOURCE_DIR}/script/postbuild.sh"
        "$<TARGET_FILE:${PROJECT_NAME}.elf>"
        "${GENERATE_BINARY_TOOL}"
        "${GENERATE_AARCH64_BINARY_TOOL}"
        "ADDRESS_RANGE_MODE"

    COMMAND ${CMAKE_COMMAND} -E echo "PostBuild.cmake complete"
)

if(RASC_TOOLCHAIN_NAME STREQUAL "GCC")
    foreach(obj IN LISTS SECONDARY_OBJECTS)
        if(EXISTS "${obj}")
            target_sources(${PROJECT_NAME}.elf PRIVATE "${obj}")
        endif()
    endforeach()

elseif(RASC_TOOLCHAIN_NAME STREQUAL "IAR")
    foreach(item ${SECONDARY_OBJECTS})
        string(REPLACE "|" ";" pair "${item}")
        list(GET pair 0 symbol)
        list(GET pair 1 bin_file)

        if(EXISTS "${bin_file}")
            target_link_options(${PROJECT_NAME}.elf PRIVATE
                "--keep=${symbol}"
                "--image_input=${bin_file},${symbol},${symbol},8"
            )
        endif()
    endforeach()

endif()