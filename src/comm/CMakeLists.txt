set(COMM_SOURCES
    comm_dio.c
    comm_uart.c
    comm_ble.c
    comm_http.c
)

add_library(comm STATIC ${COMM_SOURCES})
target_include_directories(comm PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(comm PUBLIC core hal)
