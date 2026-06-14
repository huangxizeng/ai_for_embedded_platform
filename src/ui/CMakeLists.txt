set(UI_SOURCES
    ui_core.c
    ui_pages.c
)

add_library(ui STATIC ${UI_SOURCES})
target_include_directories(ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(ui PUBLIC core)
