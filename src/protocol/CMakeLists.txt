set(PROTOCOL_SOURCES
    protocol_core.c
    protocols/modbus_rtu/modbus_rtu.c
    protocols/modbus_rtu/modbus_rtu_codec.c
    protocols/modbus_rtu/modbus_rtu_handler.c
    protocols/modbus_tcp/modbus_tcp.c
    protocols/modbus_tcp/modbus_tcp_codec.c
    protocols/modbus_tcp/modbus_tcp_handler.c
    protocols/custom_binary/custom_binary.c
    protocols/custom_binary/custom_binary_codec.c
    protocols/custom_binary/custom_binary_handler.c
)

add_library(protocol STATIC ${PROTOCOL_SOURCES})
target_include_directories(protocol PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}
)
target_link_libraries(protocol PUBLIC core hal)
