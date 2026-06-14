set(STORAGE_SOURCES
    storage_kv.c
    backends/storage_flash.c
)

add_library(storage STATIC ${STORAGE_SOURCES})
target_include_directories(storage PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(storage PUBLIC core hal)
