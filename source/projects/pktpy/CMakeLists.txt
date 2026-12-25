include(${CMAKE_CURRENT_SOURCE_DIR}/../../max-sdk-base/script/max-pretarget.cmake)


cmake_minimum_required(VERSION 3.10)


set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_BUILD_TYPE "Release")


file(GLOB PROJECT_SRC
    "*.h"
	"*.c"
    "*.cpp"
)
# In the pktpy_vm library: they need pocketpy's definitions.
list(FILTER PROJECT_SRC EXCLUDE REGEX "/(vm_timeout|builtin_modules)\\.c$")

include_directories( 
	"${MAX_SDK_INCLUDES}"
	"${MAX_SDK_MSP_INCLUDES}"
	"${MAX_SDK_JIT_INCLUDES}"
)

add_library( 
	${PROJECT_NAME} 
	MODULE
	${PROJECT_SRC}
)

target_include_directories(
	${PROJECT_NAME}
	PUBLIC
	${CMAKE_CURRENT_SOURCE_DIR}
    ${THIRDPARTY_DEPS}/pocketpy
)

target_link_libraries(
    ${PROJECT_NAME}
    PUBLIC
    pktpy_vm
)


include(${CMAKE_CURRENT_SOURCE_DIR}/../../max-sdk-base/script/max-posttarget.cmake)

# /std:c11 implies /Zc:preprocessor, under which the SDK's C74_VARFUN
# (object_method, object_new) does not expand.
if (MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /Zc:preprocessor-)
endif ()


add_executable(pktpy_object_module_test tests/object_module_test.c object_module.c)
target_include_directories(pktpy_object_module_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(pktpy_object_module_test PRIVATE pocketpy)
add_test(NAME pktpy_object_module_test COMMAND pktpy_object_module_test)

# repl.c against pocketpy, without Max: it calls no Max functions.
add_executable(pktpy_repl_test tests/repl_test.c repl.c)
target_include_directories(pktpy_repl_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${MAX_SDK_INCLUDES})
target_link_libraries(pktpy_repl_test PRIVATE pocketpy)
add_test(NAME pktpy_repl_test COMMAND pktpy_repl_test)

add_executable(pktpy_convert_test tests/convert_test.c convert.c)
target_include_directories(pktpy_convert_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${MAX_SDK_INCLUDES})
target_link_libraries(pktpy_convert_test PRIVATE pocketpy)
add_test(NAME pktpy_convert_test COMMAND pktpy_convert_test)

add_executable(pktpy_timeout_test tests/vm_timeout_test.c)
target_link_libraries(pktpy_timeout_test PRIVATE pktpy_vm)
add_test(NAME pktpy_timeout_test COMMAND pktpy_timeout_test)

# The tests of modules/ in pocketpy, also with the variants in modules_c/; pytest runs
# them in CPython.
add_executable(pktpy_modules_test tests/modules_test.c)
target_link_libraries(pktpy_modules_test PRIVATE pktpy_vm)
foreach(module clocking music sequencer)
    add_test(NAME pktpy_${module}_test
        COMMAND pktpy_modules_test ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_${module}.py)
    add_test(NAME pktpy_${module}_c_test
        COMMAND pktpy_modules_test ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_${module}.py c)
endforeach()
add_executable(pktpy_modules_diff_test tests/modules_diff_test.c)
target_link_libraries(pktpy_modules_diff_test PRIVATE pktpy_vm)
add_test(NAME pktpy_modules_diff_test
    COMMAND pktpy_modules_diff_test ${CMAKE_CURRENT_SOURCE_DIR}/tests/modules_diff.py)
add_executable(pktpy_modules_bench EXCLUDE_FROM_ALL tests/modules_bench.c)
target_link_libraries(pktpy_modules_bench PRIVATE pktpy_vm)

add_executable(pktpy_preset_test tests/preset_test.c)
add_test(NAME pktpy_preset_test COMMAND pktpy_preset_test)

add_executable(pktpy_deferred_test tests/deferred_test.c deferred.c)
target_include_directories(pktpy_deferred_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(pktpy_deferred_test PRIVATE pocketpy)
add_test(NAME pktpy_deferred_test COMMAND pktpy_deferred_test)

# The api module against fake Max functions. It has its own pocketpy, built with
# assertions and AddressSanitizer: the release library hides wrong return
# statuses and missing exceptions. Not on Windows: the fakes are untested with
# the SDK's import declarations.
if (NOT WIN32)
    file(GLOB_RECURSE POCKETPY_CHECKED_SRC ${THIRDPARTY_DEPS}/pocketpy/src/*.c)
    add_executable(pktpy_api_test EXCLUDE_FROM_ALL
        tests/api_test.c tests/api_test_stubs.c deferred.c object_module.c
        vm_timeout.c builtin_modules.c modules_c/clocking.c modules_c/cmod.c
        modules_c/music.c modules_c/sequencer.c ${POCKETPY_CHECKED_SRC})
    add_dependencies(pktpy_api_test pktpy_vm)    # makes the module headers
    target_include_directories(pktpy_api_test PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR} ${PKTPY_GENERATED} ${THIRDPARTY_DEPS}/pocketpy/include
        ${MAX_SDK_INCLUDES} ${MAX_SDK_MSP_INCLUDES} ${MAX_SDK_JIT_INCLUDES})
    target_compile_definitions(pktpy_api_test PRIVATE
        PK_ENABLE_OS=1 PK_ENABLE_THREADS=1 PK_ENABLE_DETERMINISM=1
        PK_ENABLE_WATCHDOG=1 PK_ENABLE_CUSTOM_SNAME=0 PK_ENABLE_DLL=1)
    target_compile_options(pktpy_api_test PRIVATE -UNDEBUG -O1 -g -w -fsanitize=address)
    target_link_options(pktpy_api_test PRIVATE -fsanitize=address)
    add_test(NAME pktpy_api_test COMMAND pktpy_api_test)
endif ()

if (APPLE)
    # Export only the entry point: pocketpy's symbols stay private.
    target_link_libraries(${PROJECT_NAME} PRIVATE "-Wl,-exported_symbol,_ext_main")
endif ()
