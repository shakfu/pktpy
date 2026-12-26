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
# pktpy_api.h, shared with pktpy, calls into deferred.c and object_module.c.
list(APPEND PROJECT_SRC
    ${CMAKE_CURRENT_SOURCE_DIR}/../pktpy/deferred.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../pktpy/editor.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../pktpy/object_module.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../pktpy/convert.c)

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
    ${CMAKE_CURRENT_SOURCE_DIR}/../pktpy
    ${CMAKE_CURRENT_SOURCE_DIR}/../pktpy/api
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


# call.c against pocketpy, without Max: it calls no Max functions.
add_executable(pktpy_ext_call_test tests/call_test.c call.c ../pktpy/convert.c ../pktpy/object_module.c)
target_include_directories(pktpy_ext_call_test PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/../pktpy ${MAX_SDK_INCLUDES})
target_link_libraries(pktpy_ext_call_test PRIVATE pocketpy)
add_test(NAME pktpy_ext_call_test COMMAND pktpy_ext_call_test)

if (APPLE)
    # Export only the entry point: pocketpy's symbols stay private.
    target_link_libraries(${PROJECT_NAME} PRIVATE "-Wl,-exported_symbol,_ext_main")
endif ()
