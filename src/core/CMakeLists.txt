set(CORE_SOURCES
    event_bus.c
    module.c
    log.c
    config.c
    mutex.c
)

add_library(core STATIC ${CORE_SOURCES})
target_include_directories(core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
