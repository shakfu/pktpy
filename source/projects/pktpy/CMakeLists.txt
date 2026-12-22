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
    pocketpy
)


include(${CMAKE_CURRENT_SOURCE_DIR}/../../max-sdk-base/script/max-posttarget.cmake)


# repl.c against pocketpy, without Max: it calls no Max functions.
add_executable(pktpy_repl_test tests/repl_test.c repl.c)
target_include_directories(pktpy_repl_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${MAX_SDK_INCLUDES})
target_link_libraries(pktpy_repl_test PRIVATE pocketpy)
add_test(NAME pktpy_repl_test COMMAND pktpy_repl_test)

add_executable(pktpy_convert_test tests/convert_test.c convert.c)
target_include_directories(pktpy_convert_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${MAX_SDK_INCLUDES})
target_link_libraries(pktpy_convert_test PRIVATE pocketpy)
add_test(NAME pktpy_convert_test COMMAND pktpy_convert_test)

add_executable(pktpy_deferred_test tests/deferred_test.c deferred.c)
target_include_directories(pktpy_deferred_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(pktpy_deferred_test PRIVATE pocketpy)
add_test(NAME pktpy_deferred_test COMMAND pktpy_deferred_test)

if (APPLE)
    # Export only the entry point: pocketpy's symbols stay private.
    target_link_libraries(${PROJECT_NAME} PRIVATE "-Wl,-exported_symbol,_ext_main")
endif ()
