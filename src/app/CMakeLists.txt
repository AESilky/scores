# Library: Application (APP) functionality (obj only)
add_library(app INTERFACE)

target_sources(app INTERFACE
  app.c
  appops.c
)

target_include_directories(app INTERFACE
  ${CMAKE_CURRENT_LIST_DIR}
  ${CMAKE_CURRENT_LIST_DIR}/include
)
if(SHELL_ENABLE)
    target_include_directories(app INTERFACE
        ${CMAKE_SOURCE_DIR}/lib/shell/src/include
    )
endif()


target_link_libraries(app INTERFACE
  darts
  dskops
  scorekeeper
  setup
  pico_stdlib
)
if(SHELL_ENABLE)
    target_link_libraries(app INTERFACE shell)
else()
    target_link_libraries(app INTERFACE shell_stub)
endif()

add_subdirectory(darts)
add_subdirectory(scorekeeper)
