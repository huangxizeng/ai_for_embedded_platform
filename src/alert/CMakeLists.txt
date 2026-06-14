set(ALERT_SOURCES
    alert.c
    alert_manager.c
)

add_library(alert STATIC ${ALERT_SOURCES})
target_include_directories(alert PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(alert PUBLIC core hal)
