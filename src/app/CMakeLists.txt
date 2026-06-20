set(APP_SOURCES
    main.c
)

add_executable(embedded_app ${APP_SOURCES})
target_include_directories(embedded_app PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

set(APP_LINK_LIBS hal)

if(MODULE_ALERT)
    list(APPEND APP_LINK_LIBS alert)
endif()
if(MODULE_STORAGE)
    list(APPEND APP_LINK_LIBS storage)
endif()
if(MODULE_COMM)
    list(APPEND APP_LINK_LIBS comm)
endif()
if(MODULE_PROTOCOL)
    list(APPEND APP_LINK_LIBS protocol)
endif()
if(MODULE_DEVICE)
    list(APPEND APP_LINK_LIBS device)
endif()
if(MODULE_UI_LVGL)
    list(APPEND APP_LINK_LIBS ui)
endif()

list(APPEND APP_LINK_LIBS core)

if(MSVC)
    target_link_libraries(embedded_app PRIVATE ${APP_LINK_LIBS})
else()
    target_link_libraries(embedded_app PRIVATE -Wl,--start-group ${APP_LINK_LIBS} -Wl,--end-group)
endif()
