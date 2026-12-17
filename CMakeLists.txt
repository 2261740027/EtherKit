# Please see README.md for build instructions

cmake_minimum_required(VERSION 3.16.4...4.4.3)

set(CMAKE_SYSTEM_NAME Generic)

set(CMAKE_SYSTEM_PROCESSOR arm)

# Use add_library() with the STATIC option to name the source file in the generated project.
# This avoids running the linker and is intended for use with cross-compiling toolchains that
# cannot link without custom flags or linker scripts
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(CMAKE_CONFIGURATION_TYPES Debug Release RelWithDebInfo MinSizeRel)

if(BUILD_KIT)
	message(NOTICE "Build Kit is defined as ${BUILD_KIT}")
endif()

message(NOTICE "CMAKE_CURRENT_BINARY_DIR is defined as ${CMAKE_CURRENT_BINARY_DIR}")

get_property(isMultiConfig GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)

if(isMultiConfig)
    message(NOTICE "Multi-config generator(${CMAKE_GENERATOR}) is active")
else()
    message(NOTICE "Single-config generator(${CMAKE_GENERATOR}) is active")
	if(DEFINED CMAKE_BUILD_TYPE)
	 	message(NOTICE "CMAKE_BUILD_TYPE is defined as ${CMAKE_BUILD_TYPE}")
	elseif(DEFINED BUILD_TYPE)
		set(CMAKE_BUILD_TYPE ${BUILD_TYPE})
		message(NOTICE "CMAKE_BUILD_TYPE is set to BUILD_TYPE ENV ${CMAKE_BUILD_TYPE}")
	else()
		message(FATAL_ERROR "Please specify the CMAKE_BUILD_TYPE with -DCMAKE_BUILD_TYPE=")
	endif()
    #set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/${CMAKE_BUILD_TYPE})
	message(NOTICE "CMAKE_RUNTIME_OUTPUT_DIRECTORY is defined as ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")
endif()

# Project configuration
project(EtherKit
	VERSION 1.0.0
	LANGUAGES C CXX ASM)

set(CMAKE_CROSSCOMPILING "TRUE")
set(CMAKE_EXPORT_COMPILE_COMMANDS "TRUE")

include(${CMAKE_CURRENT_LIST_DIR}/Config.cmake)

include(${CMAKE_CURRENT_LIST_DIR}/cmake/GeneratedCfg.cmake)

# RASC scans src recursively. Only the module manifests below own those files.
file(GLOB_RECURSE ETHERKIT_PROJECT_FILES LIST_DIRECTORIES false
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*")
list(APPEND EXCLUDED_SOURCE_FILES ${ETHERKIT_PROJECT_FILES})
include(${CMAKE_CURRENT_LIST_DIR}/cmake/GeneratedSrc.cmake)

add_library(etherkit_flags INTERFACE)
target_compile_options(etherkit_flags INTERFACE ${RASC_CMAKE_C_FLAGS})
target_compile_definitions(etherkit_flags INTERFACE ${RASC_CMAKE_DEFINITIONS})

# Keep the generated target's BSP include paths private to hardware drivers.
add_library(etherkit_fsp INTERFACE)
get_target_property(fsp_includes ${PROJECT_NAME}.elf INCLUDE_DIRECTORIES)
target_include_directories(etherkit_fsp INTERFACE ${fsp_includes})

add_subdirectory(src)
set_property(TARGET ${PROJECT_NAME}.elf APPEND PROPERTY LINK_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/script/fsp_xspi0_boot.ld")
