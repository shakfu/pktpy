# pktpy_repl: interactive console box for [pktpy], on mx-code's console (mxrepl.h).
# Copied from py's py_repl. Runs code in a linked pktpy object through its A_CANT
# repl methods (py_repl_abi.h); links neither pocketpy nor MSP.
mxcode_add_external(SOURCES pktpy_repl.cpp REPL)
target_include_directories(pktpy_repl PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../pktpy) # py_repl_abi.h
target_link_libraries(pktpy_repl PRIVATE pktpy_code_core) # PySyntax, Python names
