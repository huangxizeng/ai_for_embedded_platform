set(DEVICE_SOURCES
    device.c
    device_state.c
    device_registry.c
)

add_library(device STATIC ${DEVICE_SOURCES})
target_include_directories(device PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(device PUBLIC core hal)
