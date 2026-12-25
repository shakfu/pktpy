cmake_minimum_required(VERSION 3.19)

string(REGEX REPLACE "(.*)/" "" THIS_FOLDER_NAME "${CMAKE_CURRENT_SOURCE_DIR}")
project(${THIS_FOLDER_NAME})

option(C74_BUILD_FAT "Build Universal Externals" OFF) # not supported (you're on your own! :-)
option(ENABLE_LTO "enable link-time / interprocedural optimization" OFF)

# campatible with 3.5
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

# common string variables
set(THIRDPARTY_DEPS ${CMAKE_SOURCE_DIR}/source/thirdparty)

# string options
set(BUILD_TARGETS "" CACHE STRING "specify build targets")

# use ccache if available
find_program(CCACHE_PROGRAM ccache)
if(CCACHE_PROGRAM)
    message(STATUS "Found ccache in ${CCACHE_PROGRAM}")
    set_property(GLOBAL PROPERTY RULE_LAUNCH_COMPILE "${CCACHE_PROGRAM}")
endif()

if (ENABLE_LTO_IPO)
    include(CheckIPOSupported)
    check_ipo_supported(RESULT ipo_lto_supported OUTPUT check_lto_ipo_error)
    if(ipo_lto_supported)
        set(CMAKE_INTERPROCEDURAL_OPTIMIZATION ON)
        message(STATUS "IPO / LTO enabled")
    else()
        message(STATUS "IPO / LTO not supported: <${check_lto_ipo_error}>")
    endif()
endif()

message(STATUS "CMAKE_SYSTEM_NAME: ${CMAKE_SYSTEM_NAME}")

if (CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    if (${CMAKE_GENERATOR} MATCHES "Xcode")
            if (${XCODE_VERSION} VERSION_LESS 10)
                message(STATUS "Xcode 10 or higher is required. Please install from the Mac App Store.")
                return ()
            # elseif(${XCODE_VERSION} VERSION_GREATER_EQUAL 12)
            #     set(C74_BUILD_FAT YES)
            endif ()
    endif ()

    if (NOT CMAKE_OSX_ARCHITECTURES)
        if(C74_BUILD_FAT)
            set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "macOS architecture" FORCE)
        else()
            set(CMAKE_OSX_ARCHITECTURES ${CMAKE_SYSTEM_PROCESSOR} CACHE STRING "macOS architecture" FORCE)
        endif()
        message("CMAKE_OSX_ARCHITECTURES set to ${CMAKE_OSX_ARCHITECTURES}")
    endif()

    # i.e check if homebrew is used, set local prefix accordingly
    set(local_prefix "/usr/local")
    execute_process(
        COMMAND brew --prefix
        OUTPUT_VARIABLE homebrew_prefix
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )
    if(DEFINED homebrew_prefix)
        set(HAS_HOMEBREW 1)
        set(local_prefix ${homebrew_prefix})
    endif()
endif()

list(APPEND BUILD_TARGETS pktpy pktpy_ext pktpy_code pktpy_repl)

# max-pretarget.cmake builds externals with /MT; the static libs must match.
if (MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif ()

# build shared thirdparty dependencies
# The watchdog is used by vm_timeout.c.
set(PK_ENABLE_WATCHDOG ON CACHE BOOL "" FORCE)
add_subdirectory(${THIRDPARTY_DEPS})

# modules/*.py as C arrays, for builtin_modules.c
set(PKTPY_SHARED ${CMAKE_SOURCE_DIR}/source/projects/pktpy)
set(PKTPY_GENERATED ${CMAKE_BINARY_DIR}/generated)
set(PKTPY_MODULE_HEADERS "")
foreach(module clocking music sequencer)
    set(header ${PKTPY_GENERATED}/${module}_source.h)
    add_custom_command(
        OUTPUT ${header}
        COMMAND ${CMAKE_COMMAND} -DINPUT=${PKTPY_SHARED}/modules/${module}.py -DNAME=${module}_source
            -DOUTPUT=${header} -P ${CMAKE_SOURCE_DIR}/source/scripts/embed.cmake
        DEPENDS ${PKTPY_SHARED}/modules/${module}.py ${CMAKE_SOURCE_DIR}/source/scripts/embed.cmake
    )
    list(APPEND PKTPY_MODULE_HEADERS ${header})
endforeach()

# Used by pktpy and pktpy_ext, with pocketpy's definitions
add_library(pktpy_vm STATIC
    ${PKTPY_SHARED}/vm_timeout.c ${PKTPY_SHARED}/builtin_modules.c ${PKTPY_MODULE_HEADERS})
set_target_properties(pktpy_vm PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON POSITION_INDEPENDENT_CODE ON)
target_include_directories(pktpy_vm PUBLIC ${PKTPY_SHARED} PRIVATE ${PKTPY_GENERATED})
target_compile_definitions(pktpy_vm PRIVATE $<TARGET_PROPERTY:pocketpy,COMPILE_DEFINITIONS>)
target_compile_options(pktpy_vm PRIVATE $<TARGET_PROPERTY:pocketpy,COMPILE_OPTIONS>)
target_link_libraries(pktpy_vm PUBLIC pocketpy)

# C variants of modules/*.py, compared with them by the tests. Not in the externals:
# see docs/dev/modules_in_c.md. -O2 as pocketpy.
add_library(pktpy_modules_c STATIC EXCLUDE_FROM_ALL
    ${PKTPY_SHARED}/modules_c/clocking.c ${PKTPY_SHARED}/modules_c/cmod.c
    ${PKTPY_SHARED}/modules_c/music.c ${PKTPY_SHARED}/modules_c/sequencer.c)
set_target_properties(pktpy_modules_c PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
target_include_directories(pktpy_modules_c PUBLIC ${PKTPY_SHARED})
target_compile_options(pktpy_modules_c PRIVATE "$<$<NOT:$<C_COMPILER_ID:MSVC>>:-O2;-ffp-contract=off>")
target_link_libraries(pktpy_modules_c PUBLIC pocketpy)

enable_testing()

# mx-code: editor library for pktpy_code and pktpy_repl; defines mxcode_add_external.
set(MXCODE_DIR ${THIRDPARTY_DEPS}/mx-code CACHE PATH "mx-code checkout")
if (NOT EXISTS ${MXCODE_DIR}/cmake/mxcode.cmake)
    message(FATAL_ERROR "mx-code not found at ${MXCODE_DIR}: run make update-submodules")
endif ()
set(MAX_SDK_BASE ${CMAKE_SOURCE_DIR}/source/max-sdk-base)
add_subdirectory(${MXCODE_DIR} mx-code)


foreach(proj ${BUILD_TARGETS})
    add_subdirectory(${CMAKE_SOURCE_DIR}/source/projects/${proj})
endforeach()

# cache cleanup at end of build
unset(C74_BUILD_FAT CACHE)
unset(ENABLE_LTO CACHE)
unset(BUILD_TARGETS CACHE)
