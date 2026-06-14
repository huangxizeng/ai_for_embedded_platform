include(FetchContent)
FetchContent_Declare(
    unity
    GIT_REPOSITORY https://github.com/ThrowTheSwitch/Unity.git
    GIT_TAG        v2.5.2
)
FetchContent_MakeAvailable(unity)

function(add_test_executable NAME)
    add_executable(${NAME} ${ARGN})
    target_link_libraries(${NAME} PRIVATE unity core hal alert storage comm protocol device)
    add_test(NAME ${NAME} COMMAND ${NAME})
endfunction()

add_test_executable(test_event_bus test_event_bus.c)
add_test_executable(test_alert test_alert.c)
add_test_executable(test_storage_kv test_storage_kv.c)
add_test_executable(test_protocol_modbus test_protocol_modbus.c)
add_test_executable(test_device_state test_device_state.c)
